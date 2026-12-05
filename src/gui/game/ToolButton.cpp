#include "ToolButton.h"
#include "graphics/Graphics.h"
#include "graphics/FontReader.h"
#include <algorithm>
#include <vector>
#include "graphics/VideoBuffer.h"
#include "Favorite.h"
#include <SDL.h>

ToolButton::ToolButton(ui::Point position, ui::Point size, String text, ByteString toolIdentifier, String toolTip):
	ui::Button(position, size, text, toolTip),
	toolIdentifier(toolIdentifier)
{
	SetSelectionState(-1);
	Appearance.BorderActive = ui::Colour(255, 0, 0);
	Appearance.BorderFavorite = ui::Colour(255, 255, 0);

	//don't use "..." on elements that have long names
	bool hasHyphen = false;
    for (auto ch : ButtonText)
        if (ch == '-')
            hasHyphen = true;

    buttonDisplayText = hasHyphen ? ButtonText : ButtonText.Substr(0, 7);
	Component::TextPosition(buttonDisplayText);
}

void ToolButton::OnMouseDown(int x, int y, unsigned int button)
{
	if (MouseDownInside)
	{
		isButtonDown = true;
	}
}

void ToolButton::OnMouseClick(int x, int y, unsigned int button)
{
	if(isButtonDown)
	{
		isButtonDown = false;
		if(button == SDL_BUTTON_LEFT)
			SetSelectionState(0);
		if(button == SDL_BUTTON_RIGHT)
			SetSelectionState(1);
		if(button == SDL_BUTTON_MIDDLE)
			SetSelectionState(2);
		DoAction();
	}
}

void ToolButton::OnMouseUp(int x, int y, unsigned int button)
{
	// mouse was unclicked, reset variables in case the unclick happened outside
	isButtonDown = false;
}

void ToolButton::Draw(const ui::Point& screenPos)
{
	Graphics * g = GetGraphics();
	auto rect = ClipRect;
	if (ClipRect.size.X && ClipRect.size.Y)
		g->SwapClipRect(rect); // old cliprect is now in rect

	int totalColour = Appearance.BackgroundInactive.Blue + (3*Appearance.BackgroundInactive.Green) + (2*Appearance.BackgroundInactive.Red);

	if (Appearance.GetTexture())
	{
		auto *tex = Appearance.GetTexture();
		g->BlendImage(tex->Data(), 255, RectSized(screenPos + Vec2{ 2, 2 }, tex->Size()));
	}
	else
	{
		g->BlendFilledRect(RectSized(screenPos + Vec2{ 2, 2 }, Size - Vec2{ 4, 4 }), Appearance.BackgroundInactive);
	}

	if (isMouseInside && currentSelection == -1)
	{
		g->BlendRect(RectSized(screenPos, Size), Appearance.BorderActive);
	}
	else
	{
		g->BlendRect(RectSized(screenPos, Size), Appearance.BorderInactive);
	}
	if (Favorite::Ref().IsFavorite(toolIdentifier))
	{
		g->BlendText(screenPos, 0xE068, Appearance.BorderFavorite);
	}


    auto drawCompactLine = [&](String const &line, int topY, RGBA colour)
    {
        if (line.empty())
            return;

        int naturalWidth = 0;
        int glyphCount = static_cast<int>(line.size());

        for (auto ch : line)
        {
            FontReader reader(ch);
            naturalWidth += reader.GetWidth();
        }

        constexpr int letterSpacing = 1;
        int availableWidth = Size.X - 4;
        int gapsWidth = (glyphCount - 1) * letterSpacing;

        int scale = 1000;
        if (naturalWidth + gapsWidth > availableWidth && naturalWidth > 0)
        {
            int widthForGlyphs = availableWidth - gapsWidth;
            if (widthForGlyphs < glyphCount)
                widthForGlyphs = glyphCount;
            scale = std::max(1, widthForGlyphs * 1000 / naturalWidth);
        }

        int totalWidth = gapsWidth;
        for (auto ch : line)
        {
            FontReader reader(ch);
            totalWidth += std::max(1, (reader.GetWidth() * scale + 500) / 1000);
        }

        int cursorX = screenPos.X + (Size.X - totalWidth) / 2;

        for (auto ch : line)
        {
            FontReader reader(ch);
            int sourceWidth = reader.GetWidth();
            int targetWidth = std::max(1, (sourceWidth * scale + 500) / 1000);

            std::vector<int> pixels(sourceWidth * FONT_H);
            for (auto &pixel : pixels)
                pixel = reader.NextPixel();

            for (int y = 0; y < FONT_H; y++)
            {
                for (int x = 0; x < targetWidth; x++)
                {
                    int sourceX = x * sourceWidth / targetWidth;
                    int coverage = pixels[y * sourceWidth + sourceX];

                    if (coverage)
                    {
                        int alpha = coverage == 1 ? 170 : coverage == 2 ? 225 : 255;
                        g->BlendPixel(
                            Vec2<int>{ cursorX + x, topY + y },
                            colour.NoAlpha().WithAlpha(alpha)
                        );
                    }
                }
            }

            cursorX += targetWidth + letterSpacing;
        }
    };

    String firstLine;
    String secondLine;
    bool splitLine = false;

    for (auto ch : buttonDisplayText)
    {
        if (ch == '-' && !splitLine)
        {
            splitLine = true;
            continue;
        }

        if (splitLine)
            secondLine += ch;
        else
            firstLine += ch;
    }

    constexpr int textHeight = FONT_H;
    constexpr int lineGap = 0;
    int blockHeight = splitLine ? textHeight * 2 + lineGap : textHeight;
    int blockY = screenPos.Y + (Size.Y - blockHeight) / 2;

    auto textColour = totalColour < 544
        ? (0xFFFFFF_rgb).WithAlpha(255)
        : (0x000000_rgb).WithAlpha(255);

    drawCompactLine(firstLine, blockY, textColour);

    if (splitLine)
        drawCompactLine(secondLine, blockY + textHeight + lineGap, textColour);

    if (ClipRect.size.X && ClipRect.size.Y)
		g->SwapClipRect(rect); // apply old clip rect
}

void ToolButton::SetSelectionState(int state)
{
	currentSelection = state;
	switch(state)
	{
	case 0:
		Appearance.BorderInactive = ui::Colour(255, 0, 0);
		break;
	case 1:
		Appearance.BorderInactive = ui::Colour(0, 0, 255);
		break;
	case 2:
		Appearance.BorderInactive = ui::Colour(0, 255, 0);
		break;
	case 3:
		Appearance.BorderInactive = ui::Colour(0, 255, 255);
		break;
	default:
		Appearance.BorderInactive = ui::Colour(0, 0, 0);
		break;
	}
}

int ToolButton::GetSelectionState()
{
	return currentSelection;
}
