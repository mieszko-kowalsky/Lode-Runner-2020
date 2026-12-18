#include "SdlIOContext.h"
#include <iostream>
#include <thread>
#include <format>
#include <fstream>
#include <unistd.h>
#include <glad/glad.h>
#include <json.hpp>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

#include "GameConfiguration.h"
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_sdl2.h>
#include <imgui/backends/imgui_impl_opengl3.h>

void SdlIOContext::initialize() {
	if (char* base = SDL_GetBasePath()) { chdir(base); SDL_free(base); }
	buttonInputs.leftDig.setImpulseTime(0.25f);
	buttonInputs.rightDig.setImpulseTime(0.25f);
	screenParameters.updateViewPortValues(std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize));

	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	window = SDL_CreateWindow("Lode Runner 2020 - Margitai Peter Mate", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize), SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	glContext = SDL_GL_CreateContext(window);
	SDL_GL_SetSwapInterval(0);
	SDL_GL_MakeCurrent(window, glContext);
	if (!glContext) { std::cerr << "GL err: " << SDL_GetError() << std::endl; return; }
	gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
	std::cout << "OpenGL: " << glGetString(GL_VERSION) << std::endl;

	int w, h, comp;
	unsigned char* px = stbi_load("assets/textures/Runner.png", &w, &h, &comp, 4);
	if (px) {
		SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4, 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
		SDL_SetWindowIcon(window, surf);
		SDL_FreeSurface(surf);
		stbi_image_free(px);
	}
	for (int i = 0; i < SDL_NumJoysticks(); ++i) {
		if (SDL_IsGameController(i)) { controller = SDL_GameControllerOpen(i); break; }
	}
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	ImVector<ImWchar> ranges;
	ImFontGlyphRangesBuilder builder;
	builder.AddText(reinterpret_cast<const char*>(u8"áéíóöőúüű"));
	builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
	builder.BuildRanges(&ranges);
	io.Fonts->AddFontFromFileTTF("./assets/Roboto-Medium.ttf", 13, nullptr, ranges.Data);
	io.Fonts->Build();
	ImGui_ImplSDL2_InitForOpenGL(window, glContext);
	ImGui_ImplOpenGL3_Init("#version 130");
	ImGui::StyleColorsDark();
	randGen = std::mt19937(rd());
}

void SdlIOContext::terminate() {
	if (controller) SDL_GameControllerClose(controller);
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();
	SDL_GL_DeleteContext(glContext);
	SDL_DestroyWindow(window);

}

void SdlIOContext::initFrame() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL2_ProcessEvent(&event);
		if (event.type == SDL_QUIT) quit = true;
		else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
			screenParameters.updateViewPortValues(event.window.data1, event.window.data2);
			glViewport(std::get<0>(screenParameters.viewPortPosition), std::get<1>(screenParameters.viewPortPosition),
				std::get<0>(screenParameters.viewPortSize), std::get<1>(screenParameters.viewPortSize));
		}
	}
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();
	processInput();
}

void SdlIOContext::finalizeFrame() {
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	SDL_GL_SwapWindow(window);
}

void SdlIOContext::processInput() {
	SDL_PumpEvents();
	const Uint8* keys = SDL_GetKeyboardState(nullptr);
	buttonInputs.config.detect(keys[SDL_SCANCODE_C]);
	buttonInputs.pause.detect(keys[SDL_SCANCODE_ESCAPE]);
	buttonInputs.screenshot.detect(keys[SDL_SCANCODE_P]);

	bool padL = false, padR = false, padU = false, padD = false, padLDig = false, padRDig = false, padEnt = false, padSel = false;
	if (controller) {
		padL = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) < -16384;
		padR = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) > 16384;
		padU = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) < -16384;
		padD = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) > 16384;
		padRDig = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 0;
		padLDig = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 0;
		padEnt = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_START);
		padSel = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_BACK);
	}
	buttonInputs.left.detect(keys[SDL_SCANCODE_LEFT] || padL);
	buttonInputs.right.detect(keys[SDL_SCANCODE_RIGHT] || padR);
	buttonInputs.up.detect(keys[SDL_SCANCODE_UP] || padU);
	buttonInputs.down.detect(keys[SDL_SCANCODE_DOWN] || padD);
	buttonInputs.rightDig.detect(keys[SDL_SCANCODE_W] || padRDig);
	buttonInputs.leftDig.detect(keys[SDL_SCANCODE_Q] || padLDig);
	buttonInputs.enter.detect(keys[SDL_SCANCODE_RETURN] || padEnt);
	buttonInputs.select.detect(keys[SDL_SCANCODE_SPACE] || padSel);

	lAlt.detect(keys[SDL_SCANCODE_LALT]);
	if (lAlt.continuous() && buttonInputs.enter.simple()) fullscreenSwitch();
#ifndef NDEBUG
	if (keys[SDL_SCANCODE_ESCAPE]) quit = true;
#endif
}

void SdlIOContext::fullscreenSwitch() {
	fullScreen = !fullScreen;
	SDL_SetWindowFullscreen(window, fullScreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	SDL_ShowCursor(fullScreen ? SDL_DISABLE : SDL_ENABLE);
}

unsigned int SdlIOContext::loadTexture(char const* path) {
	unsigned int textureID;
	glGenTextures(1, &textureID);
	int w, h, comp;
	stbi_set_flip_vertically_on_load(true);
	unsigned char* data = stbi_load(path, &w, &h, &comp, 0);
	if (data) {
		GLenum fmt = (comp == 1) ? GL_RED : (comp == 3 ? GL_RGB : GL_RGBA);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
		float border[] = { 0.0f, 0.0f, 0.0f, 1.0f };
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}
	stbi_image_free(data);
	return textureID;
}

void SdlIOContext::takeScreenShot() {
	int w = std::get<0>(screenParameters.screenSize), h = std::get<1>(screenParameters.screenSize);
	unsigned char* buf = new unsigned char[w * h * 3];
	glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, buf);
	std::thread(&SdlIOContext::saveImage, this, buf).detach();
}

void SdlIOContext::saveImage(unsigned char* buf) {
	std::string name = "resources/screenshots/Screenshot-" + std::to_string(findScreenShotCount()) + ".png";
	stbi_flip_vertically_on_write(true);
	stbi_write_png(name.c_str(), std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize), 3, buf, 0);
	delete[] buf;
}

unsigned int SdlIOContext::findScreenShotCount() {
	for (unsigned int c = 0; ; c++) {
		std::ifstream f("resources/screenshots/Screenshot-" + std::to_string(c) + ".png");
		if (!f.good()) return c;
	}
}

void SdlIOContext::handleScreenRecording() { if (buttonInputs.screenshot.simple()) takeScreenShot(); }

void SdlIOContext::loadConfig(std::shared_ptr<GameConfiguration> cfg) {
	gameConfiguration = cfg;
	nlohmann::json data = readJson("config");
	jsonConfiguration["resolutionID"] = data.value("resolutionID", 0);
	jsonConfiguration["resolutions"] = data.value("resolutions", nlohmann::json::array());
	if (jsonConfiguration["resolutionID"] >= jsonConfiguration["resolutions"].size()) {
		jsonConfiguration["resolutions"].push_back(nlohmann::json::object());
		jsonConfiguration["resolutionID"] = jsonConfiguration["resolutions"].size() - 1;
	}
	auto& res = jsonConfiguration["resolutions"][jsonConfiguration["resolutionID"].get<int>()];
	int x = std::min(res.value("x", 1200), 4096), y = std::min(res.value("y", 720), 2160);
	res["x"] = x; res["y"] = y;
	screenParameters.screenSize = std::make_tuple(x, y);
	gameConfiguration->setPlayerSpeed(jsonConfiguration["playerSpeed"] = data.value("playerSpeed", 0.9f));
	gameConfiguration->setEnemySpeed(jsonConfiguration["enemySpeed"] = data.value("enemySpeed", 0.415f));
	gameConfiguration->setGameVersion(jsonConfiguration["levelset"] = data.value("levelset", 0));
	int lvl = jsonConfiguration["levelNr"] = data.value("levelNr", 1);
	gameConfiguration->setLevel(0, lvl); gameConfiguration->setLevel(1, lvl);
	gameConfiguration->setFramesPerSec(jsonConfiguration["FPS"] = data.value("FPS", 35));
	jsonConfiguration["language"] = data.value("language", "English");
	dumpJson("config", jsonConfiguration);
	gameConfiguration->loadTranslations(jsonConfiguration["language"], readJson("translation", "assets"));
}

void SdlIOContext::saveConfig(std::string k, std::variant<int, float, std::string> v) {
	std::visit([this, k](auto&& val) { jsonConfiguration[k] = val; }, v);
	dumpJson("config", jsonConfiguration);
}

std::array<std::array<char, 28>, 16> SdlIOContext::loadLevel(std::string fn, short nr) {
	if (!levels.count(fn)) {
		std::ifstream f(fn);
		nlohmann::json data = nlohmann::json::parse(f);
		for (auto it = data.begin(); it != data.end(); ++it) {
			short k = std::stoi(it.key());
			for (auto lit = it->begin(); lit != it->end(); ++lit) {
				std::string line = lit.value().get<std::string>();
				std::copy(line.begin(), line.end(), levels[fn][k][15 - (lit - it->begin())].begin());
			}
		}
	}
	return levels[fn][nr - 1];
}

nlohmann::json SdlIOContext::loadGeneratorLevels() { return readJson("generator"); }
void SdlIOContext::saveGeneratorLevels(nlohmann::json g) { dumpJson("generator", g); }
nlohmann::json SdlIOContext::readJson(std::string k, std::string fld) {
	std::string p = std::vformat(resourcePath, std::make_format_args(fld, k));
	std::ifstream f(p, std::ios::binary);
	if (!f.good()) { std::ofstream(p) << "{}"; return nlohmann::json::object(); }
	return nlohmann::json::parse(f);
}
void SdlIOContext::dumpJson(std::string k, nlohmann::json d, std::string fld) {
	std::ofstream(std::vformat(resourcePath, std::make_format_args(fld, k))) << d.dump(2);
}
int SdlIOContext::generateRandomNumberBetween(int d, int u) { return std::uniform_int_distribution<int>(d, u)(randGen); }
