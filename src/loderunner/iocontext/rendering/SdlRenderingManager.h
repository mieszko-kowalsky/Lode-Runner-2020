#ifndef SDL_RENDERING_MANAGER_H
#define SDL_RENDERING_MANAGER_H

#include "RenderingManager.h"
#include "iocontext/SdlIOContext.h"
#include <SDL.h>

class SdlRenderingManager : public RenderingManager {
	SDL_Renderer* renderer = nullptr;
	SDL_Texture *levelTex = nullptr, *enemyTex = nullptr, *enemyGoldTex = nullptr;
	SDL_Texture *charTex = nullptr, *origMainTex = nullptr, *champMainTex = nullptr, *levelCacheTex = nullptr;
	uint64_t lastLevelHash = 0; int cacheW = 0, cacheH = 0, lastCursor = -1, lastMainTex = -1; bool wasImguiOpen = true;
	int tileW = 0, tileH = 0, charSheetW = 0, charSheetH = 0, fontW = 0, fontH = 0;

	void drawText();
public:
	SdlRenderingManager(std::string assetFolder, std::shared_ptr<IOContext> ioContext);
	void createShaders() override {}
	void initializeLevelLayout() override;
	void initializeEnemies() override;
	void initializeCharacters() override;
	void render() override;
	void renderGenerator() override;
	void renderMainMenu(int menuCursor, int gameVersion) override;
	void terminate() override;
};
#endif
