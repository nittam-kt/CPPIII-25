#pragma once

#include <UniDx.h>

class MapData
{
public:
	typedef std::pair<int, int> Index2;

	char getData(int x, int y) const;
	int getHeight() const;
	int getWidth() const;

	std::pair<int, int> getIndex() const { return index; }
	void setIndex(std::pair<int, int> idx) { index = idx; }

	UniDx::GameObject* getGameObject() { return mapObject; }

	// ƒ[ƒh‚µ‚ÄGameObject‚ğ¶¬
	std::unique_ptr<UniDx::GameObject> load(std::u8string_view filename);

private:
	std::vector< std::string > data;
	UniDx::GameObject* mapObject;
	std::pair<int, int> index;

	std::unique_ptr<UniDx::GameObject> createMap();
};

