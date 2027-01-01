#pragma once

#include "color/Rgba.h"
#include "Vector.h"

// NOTE: Not including GLFW's OpenGL header to avoid a conflict with GLAD in client/src/main.cpp
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <functional>
#include <string>
#include <utility>
#include <vector>

class Gui
{
public:
	// NOTE: Field value meaning "not set"
	static constexpr float UNSET = -1.0f;

	enum class InitResult
	{
		OK,
		// NOTE: Assets are found relative to the working directory (ex: client not started from build/client)
		FONT_NOT_FOUND,
		GLFW_BACKEND_FAILED,
		OPENGL_BACKEND_FAILED
	};

	// NOTE: Only the keys the client uses
	enum class Key
	{
		D
	};

	/**
	 * NOTES:
	 * 	- Elements
	 * 	- Required colors (backgrounds, text) have no default (Their Draw*() asserts that they are set so a forgotten color stops the app)
	 * 	- Optional colors (hovered, active, backdrop, scrollbar) can be left empty (An empty one keeps ImGui's own color)
	 */
	struct Border
	{
		Rgba color = {};
		float height = 0.0f;
	};

	struct Font
	{
		enum class Weight
		{
			BOLD,
			REGULAR
		};
		float size = UNSET;
		Weight weight = Weight::REGULAR;
	};

	// NOTE: Both empty keeps ImGui's style colors
	struct Scrollbar
	{
		enum class Mode
		{
			// NOTE: Shown only when the content overflows
			AUTO,
			// NOTE: Never shown and the mouse wheel does not scroll
			DISABLED
		};

		Rgba color = {};
		// NOTE: Also used while the grab is dragged
		Rgba colorHovered = {};
		// NOTE: UNSET keeps ImGui's width
		float width = UNSET;
		Mode mode = Mode::AUTO;
	};

	struct WindowOptions
	{
		bool canSaveSettings = false;
		bool isTitlebarVisible = false;
		bool isResizable = false;
		bool isCollapsible = false;
		bool isMovable = false;
	};


	struct Button
	{
		std::string label;
		Border border = {};
		Vector2 size = {};
		Vector2 padding = Vector2(0.0f, 0.0f);
		Rgba bgColor = {};
		Rgba bgColorActive = {};
		Rgba bgColorHovered = {};
		Rgba textColor = {};
		Font font = {};
		float cornerRounding = 0.0f;
		bool isDisabled = false;

		std::function<void()> OnClick;
		std::function<void()> OnHover = {};
	};

	struct Circle
	{
		// NOTE: Top left of the circle's square in the same coordinates as GetPosition()
		Vector2 position = {};
		float diameter = 0.0f;
		Border border = {};
		Rgba color = {};
	};

	struct Container
	{
		struct State
		{
			bool isHovered = false;
		};

		std::string id;
		Border border = {};
		Vector2 size = {};
		Vector2 padding = Vector2(0.0f, 0.0f);
		// NOTE: An UNSET axis keeps the spacing of the parent
		Vector2 itemSpacing = Vector2(UNSET, UNSET);
		Rgba bgColor = {};
		Rgba bgColorHovered = {};
		Scrollbar scrollbar = {};
		float cornerRounding = 0.0f;
		bool isAutoResizableY = false;
		bool isAutoResizableX = false;
		float scrollY = UNSET;

		std::function<void(const State&)> DrawContent;
		std::function<void()> OnClick = {};
		std::function<void()> OnHover = {};
	};

	struct Divider
	{
		enum class Orientation
		{
			HORIZONTAL,
			VERTICAL
		};

		Rgba color = {};
		// NOTE: Thickness of the line (like Border height)
		float height = 1.0f;
		// NOTE UNSET spans the window (its width when horizontal and its height when vertical)
		float length = UNSET;
		Orientation orientation = Orientation::HORIZONTAL;
	};

	struct DropDownMenu
	{
		struct Item
		{
			std::string text;
			Rgba textColor = {};
			Rgba bgColorHovered = {};
			Rgba textColorHovered = {};

			std::function<void()> OnClick;
			std::function<void()> OnHover = {};
		};

		Border border = {};
		// NOTE: Size of the item texts (item padding is added around each text)
		Vector2 size = {};
		Vector2 outerPadding = Vector2(0.0f, 0.0f);
		Vector2 originOffset = Vector2(0.0f, 0.0f);
		Vector2 itemPadding = Vector2(0.0f, 0.0f);
		Rgba bgColor = {};
		float cornerRounding = 0.0f;
		float itemCornerRounding = 0.0f;
		std::vector<Item> items;
	};

	struct Image
	{
		unsigned int textureId = 0;
		Vector2 size = {};
		Border border = {};
		Rgba tintColor = Rgba(255, 255, 255, 255);
		float cornerRounding = 0.0f;
	};

	struct ImageButton
	{
		std::string id;
		Image image;
		Rgba tintColorHovered = {};
		Border borderHovered = {};

		std::function<void()> OnClick;
	};

	struct Modal
	{
		std::string id;
		Container headerContainer;
		Container bodyContainer;
		Border border = {};
		Vector2 size = {};
		Vector2 position = Vector2(UNSET, UNSET);
		Vector2 padding = Vector2(0.0f, 0.0f);
		// NOTE: An UNSET axis keeps the spacing of the parent
		Vector2 itemSpacing = Vector2(UNSET, UNSET);
		Rgba bgColor = {};
		Rgba backdropColor = {};
		Scrollbar scrollbar = { {}, {}, UNSET, Scrollbar::Mode::DISABLED };
		WindowOptions options = {};
		float cornerRounding = 0.0f;
	};

	struct Node
	{
		std::string name;
		Rgba textColor = {};
		Rgba bgColorHovered = {};

		std::function<void()> DrawContent;
	};

	struct Placeholder
	{
		Rgba color = {};
		std::string text;
	};

	struct Text
	{
		std::string value;
		Rgba color = {};
		Font font = {};
	};

	struct TextWrapped
	{
		Text text;
		/**
		 * NOTES:
		 * 	- Height of each line with its text centered in it (like CSS line-height)
		 * 	- UNSET keeps lines as tall as the font size
		 */
		float lineHeight = UNSET;
	};

	struct TextInput
	{
		std::string id;
		Border border = {};
		Placeholder placeholder;
		Vector2 padding = Vector2(0.0f, 0.0f);
		Rgba bgColor = {};
		Rgba textColor = {};
		// NOTE: Also used by the placeholder
		Font font = {};
		float cornerRounding = 0.0f;

		std::function<void()> OnClick = {};
	};

	struct TextInputMultiline
	{
		TextInput textInput;
		Vector2 size = {};
	};

	struct TextInputSingleline
	{
		TextInput textInput;
		float width = 0.0f;
	};

	template<typename T>
	struct SearchInput
	{
		TextInputSingleline textInputSingleline;
		Rgba suggestionBgColorHovered = {};

		std::function<std::string(const T&)> ExtractLabel;
		std::function<std::vector<T>()> OnSearch;
		std::function<void(const T&)> OnSelect;
	};

	struct TreeNode
	{
		std::string name;
		std::vector<TreeNode> children;
	};

	struct Window
	{
		std::string name;
		Vector2 size = {};
		Vector2 position = Vector2(0.0f, 0.0f);
		Vector2 padding = Vector2(0.0f, 0.0f);
		Rgba bgColor = {};
		Scrollbar scrollbar = { {}, {}, UNSET, Scrollbar::Mode::DISABLED };
		WindowOptions options = {};

		std::function<void()> DrawContent;
	};

	/**
	 * NOTES:
	 * 	- Raw elements
	 * 	- Those elements are drawn on the foreground without being clipped to any parent elements
	 * 	- They will always be drawn on top of any other elements
	 */
	struct RawText
	{
		std::string value;
		Vector2 position = {};
		Rgba color = Rgba(255, 255, 255, 255);
	};

	struct RawWindow
	{
		Vector2 minCorner = {};
		Vector2 maxCorner = {};
		Rgba bgColor = Rgba(0, 0, 0, 255);
		float cornerRounding = 0.0f;

		std::function<void()> DrawContent;
	};

	Gui() = default;

	/**
	 * NOTES:
	 * 	- Returns why Init() failed (fonts not found or an ImGui backend could not start)
	 * 	- fontSize is the size of every text whose font size is UNSET
	 */
	[[nodiscard]] InitResult Init(GLFWwindow* glfwWindow, float fontSize);
	void Destroy() const;
	void Render() const;
	void Clear() const;

	// Elements
	void DrawButton(const Button& button) const;
	void DrawCircle(const Circle& circle) const;
	void DrawContainer(const Container& container) const;
	void DrawDivider(const Divider& divider) const;
	void DrawDropDownMenu(const DropDownMenu& dropDownMenu) const;
	void DrawImage(const Image& image) const;
	void DrawImageButton(const ImageButton& imageButton) const;
	void DrawNode(const Node& node) const;
	void DrawModal(const Modal& modal) const;
	void DrawText(const Text& text) const;
	void DrawTextWrapped(const TextWrapped& textWrapped) const;
	void DrawTextInputMultiline(std::string& value, const TextInputMultiline& textInputMultiline) const;
	void DrawTextInputSingleline(std::string& value, const TextInputSingleline& textInputSingleline) const;
	void DrawTreeNode(const TreeNode& rootTreeNode) const;
	void DrawWindow(const Window& window) const;

	template<typename T>
	void DrawSearchInput(std::string& value, const SearchInput<T>& searchInput) const
	{
		DrawTextInputSingleline(value, searchInput.textInputSingleline);
		if (value.empty())
		{
			return;
		}

		std::vector<T> suggestions = searchInput.OnSearch();
		if (suggestions.empty())
		{
			return;
		}

		std::vector<DropDownMenu::Item> dropDownMenuItems = {};
		for(const T& suggestion: suggestions)
		{
			std::string label = searchInput.ExtractLabel(suggestion);

			DropDownMenu::Item dropDownMenuItem = {};
			dropDownMenuItem.text = std::move(label);
			dropDownMenuItem.textColor = searchInput.textInputSingleline.textInput.textColor;
			dropDownMenuItem.bgColorHovered = searchInput.suggestionBgColorHovered;
			dropDownMenuItem.OnClick = [&searchInput, &suggestion]() {
				searchInput.OnSelect(suggestion);
			};

			dropDownMenuItems.push_back(std::move(dropDownMenuItem));
		}

		// Calculates drop down menu size
		Vector2 dropDownMenuSize = Vector2(searchInput.textInputSingleline.width, 0.0f);
		for (const DropDownMenu::Item& dropDownMenuItem : dropDownMenuItems)
		{
			const ImVec2 textSize = ImGui::CalcTextSize(dropDownMenuItem.text.c_str());
			dropDownMenuSize.y += textSize.y;
		}

		Border dropDownMenuBorder = {};
		dropDownMenuBorder.color = searchInput.textInputSingleline.textInput.border.color;
		dropDownMenuBorder.height = 2.0f;

		DropDownMenu dropDownMenu = {};
		dropDownMenu.border = dropDownMenuBorder;
		dropDownMenu.size = dropDownMenuSize;
		dropDownMenu.outerPadding = Vector2(15.0f, 15.0f);
		dropDownMenu.bgColor = searchInput.textInputSingleline.textInput.bgColor;
		dropDownMenu.itemPadding = Vector2(0.0f, 5.0f);
		dropDownMenu.items = std::move(dropDownMenuItems);

		DrawDropDownMenu(dropDownMenu);
	}

	/**
	 * NOTES:
	 * 	- Raw elements
	 * 	- Those elements are drawn on the foreground without being clipped to any parent elements
	 * 	- They will always be drawn on top of any other elements
	 */
	void DrawRawText(const RawText& rawText) const;
	void DrawRawWindow(const RawWindow& rawWindow) const;

	// Modals helpers
	// NOTE: OpenModal() must be called from the same window that draws the modal (ImGui builds the popup id from the current window)
	void OpenModal(const std::string& id) const;
	// NOTE: CloseModal() must be called from inside the modal's content (ImGui closes the popup being drawn)
	void CloseModal() const;

	// Position helpers
	void AlignCenter(Vector2 elementSize) const;
	void AlignCenterX(float elementWidth) const;
	void AlignCenterY(float elementHeight) const;
	// NOTE: Uses ImGui::GetContentRegionAvail() so it measures the available space from where the cursor is at the moment it is called
	void DisplayInline() const;
	/**
	 * NOTES:
	 * 	- Puts the next item on the same line as the previous one
	 * 	- spacing replaces ImGui's default gap (ItemSpacing.x) between the two items
	 * 	- Use 0.0f when the size was measured without a gap so nothing overflows
	 */
	void DisplayInline(float spacing) const;
	// NOTE: The ratio goes from 0 (top or left) to 1 (bottom or right)
	void ScrollToY(float centerYRatio) const;
	void ScrollToX(float centerXRatio) const;
	[[nodiscard]] float GetScrollPositionY() const;
	[[nodiscard]] float GetScrollPositionX() const;
	[[nodiscard]] float GetMaxScrollPositionY() const;
	[[nodiscard]] float GetMaxScrollPositionX() const;
	[[nodiscard]] Vector2 GetPosition() const;
	[[nodiscard]] float GetPositionX() const;
	[[nodiscard]] float GetPositionY() const;
	void SetPosition(Vector2 position) const;
	void SetPositionX(float x) const;
	void SetPositionY(float y) const;

	// Dimension helpers
	[[nodiscard]] Vector2 GetAvailableSpace() const;
	[[nodiscard]] Vector2 GetParentContainerPaddingSize() const;
	[[nodiscard]] float GetTextInputSinglelineHeight() const;
	[[nodiscard]] Vector2 GetTextSize(const std::string& text) const;
	[[nodiscard]] Vector2 GetTextSize(const std::string& text, const Font& font) const;
	[[nodiscard]] Vector2 GetTextSize(const Text& text) const;
	[[nodiscard]] Vector2 GetViewportSize() const;

	// Clipboard helpers
	void CopyToClipboard(const std::string& text) const;

	// Keyboard helpers
	// NOTE: True once per press of Cmd + key on MacOS or Ctrl + key elsewhere
	[[nodiscard]] bool IsShortcutPressed(Key key) const;

	// Config helpers
	[[nodiscard]] float GetDeltaTime() const;

	[[nodiscard]] std::string ConvertInitResultToString(InitResult initResult) const;

private:
	struct ImagePositioned
	{
		Image image;
		Vector2 position = {};
	};

	ImFont* m_boldFont = nullptr;

	void DrawImagePositioned(const ImagePositioned& imagePositioned) const;
	// NOTE: Pops what PushItemSpacing() pushed for the same item spacing
	void PopItemSpacing(const Vector2& itemSpacing) const;
	// NOTE: Pops what PushScrollbarStyles() pushed for the same scrollbar
	void PopScrollbarStyles(const Scrollbar& scrollbar) const;
	// NOTE: Pops what PushTextFont() pushed
	void PopTextFont() const;
	void PopTextInputStyles() const;
	void PushItemSpacing(const Vector2& itemSpacing) const;
	void PushScrollbarStyles(const Scrollbar& scrollbar) const;
	// NOTE: Pushes the font with its size and weight (one ImGui font push and the caller always pops it with PopTextFont())
	void PushTextFont(const Font& font) const;
	void PushTextInputStyles(const TextInput& textInput) const;
	// NOTE: Static because ImGui takes a plain function pointer
	static int ResizeTextInputValue(ImGuiInputTextCallbackData* callbackData);
	[[nodiscard]] ImGuiKey ToImGuiKey(Key key) const;
	[[nodiscard]] ImGuiWindowFlags ToImGuiWindowFlags(const WindowOptions& windowOptions) const;
	[[nodiscard]] ImGuiWindowFlags ToImGuiWindowFlags(Scrollbar::Mode scrollbarMode) const;
	[[nodiscard]] ImU32 ToImU32(const Rgba& color) const;
	[[nodiscard]] Vector2 ToVector2(const ImVec2& vector2) const;
	[[nodiscard]] Vector4 ToVector4(const ImVec4& vector4) const;
	[[nodiscard]] ImVec2 ToImVec2(const Vector2& vector2) const;
	[[nodiscard]] ImVec4 ToImVec4(const Vector4& vector4) const;
};
