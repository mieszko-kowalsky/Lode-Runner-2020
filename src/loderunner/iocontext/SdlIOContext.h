#ifndef SDLIOCONTEXT_H
#define SDLIOCONTEXT_H

#include "IOContext.h"
#include <SDL.h>
#include <string>
#include <map>
#include <random>

class SdlIOContext : public IOContext {
	Button lAlt;
	bool fullScreen = false;
	bool quit = false;
	bool skipPresent = false;
	int digKeyPreset = 0;
	std::string resourcePath = "./{0}/{1}.json";

	void saveImage(unsigned char*);
	unsigned int findScreenShotCount();
	void fullscreenSwitch();
protected:
	nlohmann::json jsonConfiguration;
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	SDL_GameController* controller = nullptr;
	std::shared_ptr<GameConfiguration> gameConfiguration;
	std::random_device rd;
	std::mt19937 randGen;

	virtual nlohmann::json readJson(std::string key, std::string folder = "resources");
	virtual void dumpJson(std::string key, nlohmann::json, std::string folder = "resources");
public:
	void initialize() override;
	void terminate() override;
	void processInput() override;
	void initFrame() override;
	void finalizeFrame() override;
	unsigned int loadTexture(char const* path) override { return 0; }
	SDL_Texture* loadSDLTexture(char const* path, bool goldVariant = false);
	SDL_Renderer* getRenderer() { return renderer; }
	void setSkipPresent(bool s) { skipPresent = s; }
	int* getDigKeyPresetPointer() { return &digKeyPreset; }
	void takeScreenShot() override;
	void loadConfig(std::shared_ptr<GameConfiguration>) override;
	void saveConfig(std::string key, std::variant<int, float, std::string> value) override;
	std::array<std::array<char, 28>, 16> loadLevel(std::string, short) override;
	bool shouldClose() override { return !quit; }
	void handleScreenRecording() override;
	nlohmann::json loadGeneratorLevels() override;
	void saveGeneratorLevels(nlohmann::json) override;
	int generateRandomNumberBetween(int, int) override;
};
#endif
