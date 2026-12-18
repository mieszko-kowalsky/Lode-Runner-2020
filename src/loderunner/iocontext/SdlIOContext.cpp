#include "SdlIOContext.h"
#include <iostream>
#include <thread>
#include <format>
#include <fstream>
#include <unistd.h>
#include <json.hpp>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

#include "GameConfiguration.h"
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_sdl2.h>
#include <imgui/backends/imgui_impl_sdlrenderer2.h>

void SdlIOContext::initialize() {
	if (char* base = SDL_GetBasePath()) { chdir(base); SDL_free(base); }
	std::string cfgDir = "resources";
	if (access("resources", W_OK) != 0) {
		cfgDir = "/boot/home/config/settings/LodeRunner";
		system(("mkdir -p " + cfgDir + "/screenshots").c_str());
	}
	resourcePath = cfgDir + "/{1}.json";
	buttonInputs.leftDig.setImpulseTime(0.25f);
	buttonInputs.rightDig.setImpulseTime(0.25f);
	screenParameters.updateViewPortValues(std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize));

	SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
	window = SDL_CreateWindow("Lode Runner 2020 - Margitai Peter Mate", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize), SDL_WINDOW_RESIZABLE);
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	SDL_RaiseWindow(window);
	SDL_SetWindowInputFocus(window);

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
	ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer2_Init(renderer);
	ImGui::StyleColorsDark();
	randGen = std::mt19937(rd());
}

void SdlIOContext::terminate() {
	if (controller) SDL_GameControllerClose(controller);
	ImGui_ImplSDLRenderer2_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
}

void SdlIOContext::initFrame() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL2_ProcessEvent(&event);
		if (event.type == SDL_QUIT) quit = true;
		else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
			
		}
	}
	ImGui_ImplSDLRenderer2_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();
	processInput();
}

void SdlIOContext::finalizeFrame() {
	ImGui::Render();
	if (!skipPresent) {
		ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
		SDL_RenderPresent(renderer);
	}
	skipPresent = false;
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
	const SDL_Scancode lKeys[4] = { SDL_SCANCODE_Q, SDL_SCANCODE_Z, SDL_SCANCODE_A, SDL_SCANCODE_LCTRL };
	const SDL_Scancode rKeys[4] = { SDL_SCANCODE_W, SDL_SCANCODE_X, SDL_SCANCODE_S, SDL_SCANCODE_LALT };
	int p = std::clamp(digKeyPreset, 0, 3);
	buttonInputs.rightDig.detect(keys[rKeys[p]] || padRDig);
	buttonInputs.leftDig.detect(keys[lKeys[p]] || padLDig);
	buttonInputs.enter.detect(keys[SDL_SCANCODE_RETURN] || padEnt);
	buttonInputs.select.detect(keys[SDL_SCANCODE_SPACE] || padSel);
	lAlt.detect(keys[SDL_SCANCODE_LALT]);
	if (lAlt.continuous() && buttonInputs.enter.simple()) fullscreenSwitch();
	if (lAlt.continuous() && keys[SDL_SCANCODE_Q]) quit = true;
	if ((keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL]) && keys[SDL_SCANCODE_Q]) quit = true;
}

void SdlIOContext::fullscreenSwitch() {
	fullScreen = !fullScreen;
	SDL_SetWindowFullscreen(window, fullScreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	SDL_ShowCursor(fullScreen ? SDL_DISABLE : SDL_ENABLE);
}

SDL_Texture* SdlIOContext::loadSDLTexture(char const* path, bool goldVariant) {
	int w, h, comp;
	stbi_set_flip_vertically_on_load(false);
	unsigned char* data = stbi_load(path, &w, &h, &comp, 4);
	if (!data) return nullptr;
	if (goldVariant) {
		for (int i = 0; i < w * h * 4; i += 4)
			if (data[i] == 112 && data[i + 1] == 224 && data[i + 2] == 144) data[i + 2] = 255;
	}
	SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(data, w, h, 32, w * 4, 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
	SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
	SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest);
	if (!goldVariant) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
	SDL_FreeSurface(surf);
	stbi_image_free(data);
	return tex;
}

void SdlIOContext::takeScreenShot() {
	int w = std::get<0>(screenParameters.screenSize), h = std::get<1>(screenParameters.screenSize);
	unsigned char* buf = new unsigned char[w * h * 3];
	SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGB24, buf, w * 3);
	std::thread(&SdlIOContext::saveImage, this, buf).detach();
}

void SdlIOContext::saveImage(unsigned char* buf) {
	std::string name = "resources/screenshots/Screenshot-" + std::to_string(findScreenShotCount()) + ".png";
	stbi_flip_vertically_on_write(false);
	stbi_write_png(name.c_str(), std::get<0>(screenParameters.screenSize), std::get<1>(screenParameters.screenSize), 3, buf, 0);
	delete[] buf;
}

unsigned int SdlIOContext::findScreenShotCount() {
	for (unsigned int c = 0; ; c++) {
		if (!std::ifstream("resources/screenshots/Screenshot-" + std::to_string(c) + ".png").good()) return c;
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
	int x = std::min(res.value("x", 1360), 4096), y = std::min(res.value("y", 816), 2160);
	res["x"] = x; res["y"] = y;
	screenParameters.screenSize = std::make_tuple(x, y);
	gameConfiguration->setPlayerSpeed(jsonConfiguration["playerSpeed"] = data.value("playerSpeed", 0.9f));
	gameConfiguration->setEnemySpeed(jsonConfiguration["enemySpeed"] = data.value("enemySpeed", 0.415f));
	gameConfiguration->setGameVersion(jsonConfiguration["levelset"] = data.value("levelset", 0));
	int lvl = jsonConfiguration["levelNr"] = data.value("levelNr", 1);
	gameConfiguration->setLevel(0, lvl); gameConfiguration->setLevel(1, lvl);
	gameConfiguration->setFramesPerSec(jsonConfiguration["FPS"] = data.value("FPS", 30));
	jsonConfiguration["language"] = data.value("language", "English");
	digKeyPreset = jsonConfiguration["digPreset"] = data.value("digPreset", 0);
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
	std::string p = (fld == "resources") ? std::vformat(resourcePath, std::make_format_args(fld, k)) : (fld + "/" + k + ".json");
	std::ifstream f(p, std::ios::binary);
	if (!f.good()) { std::ofstream(p) << "{}"; return nlohmann::json::object(); }
	return nlohmann::json::parse(f);
}
void SdlIOContext::dumpJson(std::string k, nlohmann::json d, std::string fld) {
	std::ofstream((fld == "resources") ? std::vformat(resourcePath, std::make_format_args(fld, k)) : (fld + "/" + k + ".json")) << d.dump(2);
}
int SdlIOContext::generateRandomNumberBetween(int d, int u) { return std::uniform_int_distribution<int>(d, u)(randGen); }
