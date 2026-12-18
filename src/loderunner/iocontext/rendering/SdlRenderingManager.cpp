#include "SdlRenderingManager.h"
#include "gameplay/Brick.h"
#include "gameplay/Trapdoor.h"
#include "gameplay/Enemy.h"
#include "gameplay/Gold.h"
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

SdlRenderingManager::SdlRenderingManager(std::string assetFolder, std::shared_ptr<IOContext> ioContext)
	: RenderingManager(assetFolder, ioContext) {
	Text::initCharMap();
	this->assetFolder = assetFolder;
	this->ioContext = ioContext;
	auto sdlIO = std::static_pointer_cast<SdlIOContext>(ioContext);
	renderer = sdlIO->getRenderer();

	enemyTex = sdlIO->loadSDLTexture((assetFolder + "textures/NES - Lode Runner - Characters.png").c_str(), false);
	enemyGoldTex = sdlIO->loadSDLTexture((assetFolder + "textures/NES - Lode Runner - Characters.png").c_str(), true);
	levelTex = sdlIO->loadSDLTexture((assetFolder + "textures/NES - Lode Runner - Tileset.png").c_str());
	charTex = sdlIO->loadSDLTexture((assetFolder + "textures/ABC.png").c_str());
	origMainTex = sdlIO->loadSDLTexture((assetFolder + "textures/MainMenu.png").c_str());
	champMainTex = sdlIO->loadSDLTexture((assetFolder + "textures/Championship.png").c_str());

	SDL_QueryTexture(levelTex, nullptr, nullptr, &tileW, &tileH);
	SDL_QueryTexture(enemyTex, nullptr, nullptr, &charSheetW, &charSheetH);
	SDL_QueryTexture(charTex, nullptr, nullptr, &fontW, &fontH);
}

void SdlRenderingManager::initializeLevelLayout() {
	int brickNumber = 0;
	for (int i = 0; i < 30; i++)
		for (int j = 0; j < 18; j++)
			if (brickMap[i][j]) brickNumber++;

	levelDrawableSize = 1 + poleList.size() + concreteList.size() + brickNumber + trapdoorList.size() + goldList.size() + ladderList.size() + finishingLadderList.size();
	currentLevelDrawableSize = levelDrawableSize - finishingLadderList.size();
	levelDrawables = new float[levelDrawableSize * 4];
	levelTextureIDs = new int[levelDrawableSize];
	levelDrawables[0] = -1.0f; levelDrawables[1] = -1.0f;

	brickNumber = 0;
	for (int i = 0; i < 30; i++) {
		for (int j = 0; j < 18; j++) {
			if (brickMap[i][j]) {
				brickNumber++;
				levelDrawables[2 * brickNumber] = i; levelDrawables[2 * brickNumber + 1] = j;
				brickTextureMap[i][j] = &levelTextureIDs[brickNumber];
			}
		}
	}
	std::fill_n(levelTextureIDs + 1, brickNumber, 0);
	for (size_t k = 0; k < poleList.size(); k++) {
		int idx = k + brickNumber + 1;
		levelDrawables[2 * idx] = std::get<0>(poleList[k]); levelDrawables[2 * idx + 1] = std::get<1>(poleList[k]);
	}
	std::fill_n(levelTextureIDs + brickNumber + 1, poleList.size(), 18);
	for (size_t k = 0; k < concreteList.size(); k++) {
		int idx = k + brickNumber + poleList.size() + 1;
		levelDrawables[2 * idx] = std::get<0>(concreteList[k]); levelDrawables[2 * idx + 1] = std::get<1>(concreteList[k]);
	}
	std::fill_n(levelTextureIDs + brickNumber + poleList.size() + 1, concreteList.size(), 6);
	for (size_t k = 0; k < trapdoorList.size(); k++) {
		int idx = k + brickNumber + poleList.size() + concreteList.size() + 1;
		levelDrawables[2 * idx] = trapdoorList[k]->getPos().x; levelDrawables[2 * idx + 1] = trapdoorList[k]->getPos().y;
		trapdoorList[k]->setTexturePointer(&levelTextureIDs[idx]);
	}
	std::fill_n(levelTextureIDs + brickNumber + poleList.size() + concreteList.size() + 1, trapdoorList.size(), 0);
	goldStartIndex = brickNumber + poleList.size() + concreteList.size() + trapdoorList.size() + 1;
	goldSize = goldList.size();
	for (size_t k = 0; k < goldList.size(); k++) {
		int idx = k + goldStartIndex;
		goldList[k]->setPositionPointer(&levelDrawables[2 * idx]);
		levelDrawables[2 * idx] = goldList[k]->getPos().x; levelDrawables[2 * idx + 1] = goldList[k]->getPos().y;
	}
	std::fill_n(levelTextureIDs + goldStartIndex, goldList.size(), 36);
	ladderStartIndex = goldStartIndex + goldList.size();
	ladderSize = ladderList.size();
	for (size_t k = 0; k < ladderList.size(); k++) {
		int idx = k + ladderStartIndex;
		levelDrawables[2 * idx] = std::get<0>(ladderList[k]); levelDrawables[2 * idx + 1] = std::get<1>(ladderList[k]);
	}
	for (size_t k = 0; k < finishingLadderList.size(); k++) {
		int idx = k + ladderStartIndex + ladderSize;
		levelDrawables[2 * idx] = std::get<0>(finishingLadderList[k]); levelDrawables[2 * idx + 1] = std::get<1>(finishingLadderList[k]);
	}
	finishingLadderSize = finishingLadderList.size();
	std::fill_n(levelTextureIDs + ladderStartIndex, ladderSize + finishingLadderSize, 12);
}

void SdlRenderingManager::initializeEnemies() {
	enemyDrawableSize = enemyList.size() + 1;
	enemyDrawables = new float[2 * enemyDrawableSize];
	enemyTextureIDs = new int[enemyDrawableSize];
	enemyProperties = new int[2 * enemyDrawableSize];
	for (size_t k = 0; k < enemyList.size(); k++) {
		enemyList[k]->setTexturePointer(&enemyTextureIDs[k]);
		enemyList[k]->setPositionPointer(&enemyDrawables[2 * k]);
		enemyList[k]->setPropertyPointer(&enemyProperties[2 * k]);
	}
}

void SdlRenderingManager::initializeCharacters() {
	characterDrawableSize = 0;
	for (auto t : textList) characterDrawableSize += t->getLength();
	characterDrawables = new float[2 * characterDrawableSize];
	characterTextureIDs = new int[characterDrawableSize];
	int pos = 0;
	for (auto t : textList) {
		t->setPositionPointer(&characterDrawables[2 * pos]);
		t->setTexturePointer(&characterTextureIDs[pos]);
		t->initPointers();
		pos += t->getLength();
	}
	textList.clear();
}

void SdlRenderingManager::drawText() {
	auto& sp = ioContext->getScreenParameters();
	int vx = std::get<0>(sp.viewPortPosition), vy = std::get<1>(sp.viewPortPosition);
	int vw = std::get<0>(sp.viewPortSize), vh = std::get<1>(sp.viewPortSize);
	int cw = fontW / 16, ch = fontH / 4;
	for (int i = 0; i < characterDrawableSize; i++) {
		int tid = characterTextureIDs[i];
		SDL_Rect src = { (tid % 16) * cw, (tid / 16) * ch, cw, ch };
		float gx = characterDrawables[2 * i], gy = characterDrawables[2 * i + 1];
		SDL_Rect dst = { int(vx + (11.0f / 70.0f + gx * (3.0f / 140.0f)) * vw), int(vy + (gy / 28.0f) * vh),
						 int((3.0f / 140.0f) * vw) + 1, int((1.0f / 28.0f) * vh) + 1 };
		SDL_RenderCopy(renderer, charTex, &src, &dst);
	}
}

void SdlRenderingManager::render() {
	auto& sp = ioContext->getScreenParameters();
	int vx = std::get<0>(sp.viewPortPosition), vy = std::get<1>(sp.viewPortPosition);
	int vw = std::get<0>(sp.viewPortSize), vh = std::get<1>(sp.viewPortSize);
	uint64_t h = uint64_t(currentLevelDrawableSize) * 1099511628211ULL;
	for (int i = 0; i < currentLevelDrawableSize; i++)
		h = (h ^ uint64_t(levelTextureIDs[i] + int(levelDrawables[2 * i]) * 31)) * 1099511628211ULL;
	if (!levelCacheTex || cacheW != vw || cacheH != vh || h != lastLevelHash) {
		if (!levelCacheTex || cacheW != vw || cacheH != vh) {
			if (levelCacheTex) SDL_DestroyTexture(levelCacheTex);
			levelCacheTex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, vw, vh);
			SDL_SetTextureBlendMode(levelCacheTex, SDL_BLENDMODE_NONE);
			cacheW = vw; cacheH = vh;
		}
		SDL_SetRenderTarget(renderer, levelCacheTex);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		int tw = tileW / 11, th = tileH / 6;
		for (int i = 0; i < currentLevelDrawableSize; i++) {
			int tid = levelTextureIDs[i];
			SDL_Rect src = { (tid / 6) * tw, (tid % 6) * th, tw, th };
			SDL_Rect dst = { int((levelDrawables[2 * i] / 30.0f) * vw), int(((17.0f - levelDrawables[2 * i + 1]) / 18.0f) * vh),
							 int(vw / 30.0f) + 1, int(vh / 18.0f) + 1 };
			SDL_RenderCopy(renderer, levelTex, &src, &dst);
		}
		SDL_SetRenderTarget(renderer, nullptr);
		lastLevelHash = h;
	}
	SDL_Rect bgDst = { vx, vy, vw, vh };
	SDL_RenderCopy(renderer, levelCacheTex, nullptr, &bgDst);
	int ew = charSheetW / 12, eh = charSheetH / 6;
	for (int i = 0; i < enemyDrawableSize; i++) {
		int tid = enemyTextureIDs[i];
		int dir = enemyProperties[2 * i], gold = enemyProperties[2 * i + 1];
		SDL_Rect src = { (tid % 12) * ew, (5 - (tid / 12)) * eh, ew, eh };
		SDL_Rect dst = { int(vx + (enemyDrawables[2 * i] / 30.0f) * vw), int(vy + ((17.0f - enemyDrawables[2 * i + 1]) / 18.0f) * vh),
						 int(vw / 30.0f) + 1, int(vh / 18.0f) + 1 };
		SDL_RenderCopyEx(renderer, gold > 0 ? enemyGoldTex : enemyTex, &src, &dst, 0.0, nullptr, dir > 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
	}
	drawText();
}

void SdlRenderingManager::renderMainMenu(int menuCursor, int textureID) {
	auto sdlIO = std::static_pointer_cast<SdlIOContext>(ioContext);
	ImGuiWindow* w = ImGui::GetCurrentContext() ? ImGui::FindWindowByName("Lode Runner configurer###mainWindow") : nullptr;
	bool imguiOpen = w && w->WasActive;
	if (!imguiOpen && !wasImguiOpen && menuCursor == lastCursor && textureID == lastMainTex) {
		sdlIO->setSkipPresent(true);
		return;
	}
	w->WasActive ? (void)0 : (void)0;
	wasImguiOpen = imguiOpen; lastCursor = menuCursor; lastMainTex = textureID;
	if (textureID == 4) SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	else SDL_SetRenderDrawColor(renderer, 110, 93, 243, 255);
	SDL_RenderClear(renderer);
	auto& sp = ioContext->getScreenParameters();
	int vx = std::get<0>(sp.viewPortPosition), vy = std::get<1>(sp.viewPortPosition);
	int vw = std::get<0>(sp.viewPortSize), vh = std::get<1>(sp.viewPortSize);
	SDL_Rect bg = { int(vx + (11.0f / 70.0f) * vw), vy, int((48.0f / 70.0f) * vw), vh };
	SDL_RenderCopy(renderer, textureID == 3 ? origMainTex : champMainTex, nullptr, &bg);
	if (textureID == 3) {
		int cx = int(vx + (10.6f / 28.0f) * vw), cy = int(vy + (13.15f / 28.0f + menuCursor * (2.0f / 28.0f)) * vh);
		int cw = std::max(10, int((2.0f / 140.0f) * vw)), ch = std::max(10, int((0.7f / 28.0f) * vh));
		SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
		for (int step = 0; step < 5; step++) {
			SDL_Rect bar = { cx + (step * cw) / 5, cy + (step * ch) / 10, cw / 5 + 1, ch - (step * ch) / 5 };
			SDL_RenderFillRect(renderer, &bar);
		}
	}
	drawText();
}

void SdlRenderingManager::renderGenerator() {
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	auto& sp = ioContext->getScreenParameters();
	int vx = std::get<0>(sp.viewPortPosition), vy = std::get<1>(sp.viewPortPosition);
	int vw = std::get<0>(sp.viewPortSize), vh = std::get<1>(sp.viewPortSize);
	int tw = tileW / 11, th = tileH / 6;
	for (int i = 0; i < 540; i++) {
		int tid = generatorTextures[i];
		SDL_Rect src = { (tid / 6) * tw, (tid % 6) * th, tw, th };
		SDL_Rect dst = { int(vx + (generatorDrawables[2 * i] / 30.0f) * vw), int(vy + ((17.0f - generatorDrawables[2 * i + 1]) / 18.0f) * vh),
						 int(vw / 30.0f) + 1, int(vh / 18.0f) + 1 };
		SDL_RenderCopy(renderer, levelTex, &src, &dst);
	}
}

void SdlRenderingManager::terminate() {
	SDL_DestroyTexture(levelTex); SDL_DestroyTexture(enemyTex); SDL_DestroyTexture(enemyGoldTex);
	SDL_DestroyTexture(charTex); SDL_DestroyTexture(origMainTex); SDL_DestroyTexture(champMainTex); if (levelCacheTex) SDL_DestroyTexture(levelCacheTex);
}
