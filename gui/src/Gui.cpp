#include "Gui.h"

#include <imgui/imgui_internal.h>
#include <imgui/imgui_stdlib.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>

// NOTE: ImGui leaves a scroll axis unchanged when given a negative value (SetNextWindowScroll)
constexpr float IMGUI_SCROLL_UNCHANGED = -1.0f;

// **********
// * PUBLIC *
// **********
Gui::InitResult Gui::Init(GLFWwindow* glfwWindow)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	ImFont* regularFont = io.Fonts->AddFontFromFileTTF("../../assets/Lato-Regular.ttf");
	// Stores bold font in member variable to apply dynamically when needed
	m_boldFont = io.Fonts->AddFontFromFileTTF("../../assets/Lato-Bold.ttf");

	// NOTE: Undoes the context so a failed Init() leaves nothing behind
	if (regularFont == nullptr || m_boldFont == nullptr)
	{
		ImGui::DestroyContext();
		return InitResult::FONT_NOT_FOUND;
	}

	// Sets up Dear ImGui style
	ImGui::StyleColorsDark();

	/**
	 * NOTES:
	 * 	- Sets up Platform/Renderer backends
	 * 	- Each failure undoes what was set up before it so a failed Init() leaves nothing behind
	 */
	const bool isGlfwBackendInitialized = ImGui_ImplGlfw_InitForOpenGL(glfwWindow, true);
	if (!isGlfwBackendInitialized)
	{
		ImGui::DestroyContext();
		return InitResult::GLFW_BACKEND_FAILED;
	}

	const bool isOpenGlBackendInitialized = ImGui_ImplOpenGL3_Init("#version 150");
	if (!isOpenGlBackendInitialized)
	{
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
		return InitResult::OPENGL_BACKEND_FAILED;
	}

	return InitResult::OK;
}

void Gui::Destroy() const
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

void Gui::Render() const
{
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Gui::Clear() const
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

// Elements
void Gui::DrawButton(const Button& button) const
{
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, button.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ToImVec2(button.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, button.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(button.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(button.textColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(button.border.color.ToVector4()));
	if (!button.bgColorActive.IsEmpty())
	{
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ToImVec4(button.bgColorActive.ToVector4()));
	}

	if (!button.bgColorHovered.IsEmpty())
	{
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ToImVec4(button.bgColorHovered.ToVector4()));
	}

	if (button.isDisabled)
	{
		ImGui::BeginDisabled();
	}

	ImGui::Button(button.label.c_str(), ImVec2(button.size.x, button.size.y));
	if (ImGui::IsItemClicked())
	{
		button.OnClick();
	}

	if (ImGui::IsItemHovered())
	{
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		if (!!button.OnHover)
		{
			button.OnHover();
		}
	}

	if (button.isDisabled)
	{
		ImGui::EndDisabled();
	}

	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(3);
	if (!button.bgColorActive.IsEmpty())
	{
		ImGui::PopStyleColor(1);
	}

	if (!button.bgColorHovered.IsEmpty())
	{
		ImGui::PopStyleColor(1);
	}
}

void Gui::DrawCircle(const Circle& circle) const
{
	// NOTE: Window draw list draws without moving the cursor and is clipped like the rest of the window
	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

	// NOTE: Draw lists use screen coordinates so the window position and its scroll are added to the cursor-style position
	const ImVec2 windowPosition = ImGui::GetWindowPos();

	const float radius = circle.diameter * 0.5f;
	const ImU32 color = ToImU32(circle.color);
	const ImVec2 center = ImVec2(
		windowPosition.x + circle.position.x - GetScrollPositionX() + radius,
		windowPosition.y + circle.position.y - GetScrollPositionY() + radius
	);

	windowDrawList->AddCircleFilled(center, radius, color);
}

void Gui::DrawContainer(const Container& container) const
{
	ImGuiChildFlags childFlags = ImGuiChildFlags_AlwaysUseWindowPadding;
	if (container.isAutoResizableY)
	{
		childFlags |= ImGuiChildFlags_AutoResizeY;
	}

	if (container.isAutoResizableX)
	{
		childFlags |= ImGuiChildFlags_AutoResizeX;
	}

	const ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(container.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, container.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(container.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, container.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ToImVec4(container.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(container.border.color.ToVector4()));
	const int scrollbarColorsCount = PushScrollbarColors(container.scrollbar);

	if (container.scrollY != UNSET)
	{
		ImGui::SetNextWindowScroll(ImVec2(IMGUI_SCROLL_UNCHANGED, container.scrollY));
	}

	if (ImGui::BeginChild(container.id.c_str(), ToImVec2(container.size), childFlags, windowFlags))
	{
		const bool isHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
		// Draws rectangle on top of background container when is hovered
		if (isHovered && !container.bgColorHovered.IsEmpty())
		{
			ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

			ImVec2 bgPositionMin = ImGui::GetCursorScreenPos();
			ImVec2 bgPositionMax = ImVec2(bgPositionMin.x + container.size.x, bgPositionMin.y + container.size.y);
			ImU32 bgColorHovered = ToImU32(container.bgColorHovered);

			windowDrawList->AddRectFilled(
				bgPositionMin,
				bgPositionMax,
				bgColorHovered,
				container.cornerRounding
			);
		}

		if (isHovered && !!container.OnHover)
		{
			container.OnHover();
		}

		Container::State state = {};
		state.isHovered = isHovered;
		container.DrawContent(state);
	}
	ImGui::EndChild();

	// NOTE: IsItemClicked() refers to the item that was most recently defined. For a child window, the "item" representing the whole child rectangle is defined by the BeginChild() and EndChild() calls
	const bool isClicked = ImGui::IsItemClicked();
	if (isClicked && !!container.OnClick)
	{
		container.OnClick();
	}

	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(2);
	ImGui::PopStyleColor(scrollbarColorsCount);
}

void Gui::DrawDivider(const Divider& divider) const
{
	const float width = divider.width != UNSET ? divider.width : ImGui::GetWindowWidth();

	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();
	ImVec2 lineStartPosition = ImGui::GetCursorScreenPos();
	ImVec2 lineEndPosition = ImVec2(lineStartPosition.x + width, lineStartPosition.y);
	ImU32 color = ToImU32(divider.color);

	windowDrawList->AddLine(lineStartPosition, lineEndPosition, color, divider.height);
}

void Gui::DrawDropDownMenu(const DropDownMenu& dropDownMenu) const
{
	ImVec2 triggerElementBoundingBoxTopLeftCornerPosition = ImGui::GetItemRectMin();
	ImVec2 triggerElementBoundingBoxBottomRightCornerPosition = ImGui::GetItemRectMax();

	// Gets drop down menu inner rect (content rect) corners
	ImVec2 minCornerPosition = ImVec2(
		triggerElementBoundingBoxTopLeftCornerPosition.x + dropDownMenu.outerPadding.x + dropDownMenu.originOffset.x,
		triggerElementBoundingBoxBottomRightCornerPosition.y + dropDownMenu.outerPadding.y + dropDownMenu.originOffset.y
	);
	ImVec2 maxCornerPosition = ImVec2(
		minCornerPosition.x + dropDownMenu.size.x,
		minCornerPosition.y + dropDownMenu.size.y+ (dropDownMenu.lineHeight * dropDownMenu.items.size())
	);

	/**
	 * NOTES:
	 * 	- Gets drop down menu outer rect (padding rect) corners
	 * 	- Used to apply padding outside of content rect
	 */
	ImVec2 outerPaddedMinCornerPosition = ImVec2(
		minCornerPosition.x - dropDownMenu.outerPadding.x,
		minCornerPosition.y - dropDownMenu.outerPadding.y
	);
	ImVec2 outerPaddedMaxCornerPosition = ImVec2(
		maxCornerPosition.x + dropDownMenu.outerPadding.x,
		maxCornerPosition.y + dropDownMenu.outerPadding.y
	);

	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();

	ImU32 bgColor = ToImU32(dropDownMenu.bgColor);

	// Draws drop down menu outer rect (outer padding rect)
	foregroundDrawList->AddRectFilled(
		outerPaddedMinCornerPosition,
		outerPaddedMaxCornerPosition,
		bgColor,
		dropDownMenu.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);

	// Draws drop down menu inner rect (content rect)
	foregroundDrawList->AddRectFilled(
		minCornerPosition,
		maxCornerPosition,
		bgColor,
		dropDownMenu.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);

	// Draws drop down menu border
	ImU32 borderColor = ToImU32(dropDownMenu.border.color);
	foregroundDrawList->AddRect(
		outerPaddedMinCornerPosition,
		outerPaddedMaxCornerPosition,
		borderColor,
		dropDownMenu.cornerRounding,
		ImDrawFlags_RoundCornersAll,
		dropDownMenu.border.height
	);

	// Draws drop down menu items
	// NOTE: Bounding box is not applied on the border
	ImVec2 textClickableBoundingBoxMinCornerPosition = ImVec2(
		outerPaddedMinCornerPosition.x + dropDownMenu.border.height,
		minCornerPosition.y
	);
	for (const DropDownMenu::Item& dropDownMenuItem : dropDownMenu.items)
	{
		// Draws centered text
		float textPositionOffsetY = dropDownMenu.lineHeight * 0.5f;
		ImVec2 centeredTextPosition = ImVec2(minCornerPosition.x, textClickableBoundingBoxMinCornerPosition.y + textPositionOffsetY);
		ImU32 textColor = ToImU32(dropDownMenuItem.textColor);
		foregroundDrawList->AddText(
			centeredTextPosition,
			textColor,
			dropDownMenuItem.text.c_str()
		);

		// Draws rect bounding box for click and hover events
		ImVec2 textSize = ImGui::CalcTextSize(dropDownMenuItem.text.c_str());
		float textClickableBoundingBoxHeight = textSize.y + dropDownMenu.lineHeight;
		// NOTE: Bounding box is not applied on the border
		ImVec2 textClickableBoundingBoxMaxCornerPosition = ImVec2(
			outerPaddedMaxCornerPosition.x - dropDownMenu.border.height,
			textClickableBoundingBoxMinCornerPosition.y + textClickableBoundingBoxHeight
		);
		ImRect textClickableBoundingBox(textClickableBoundingBoxMinCornerPosition, textClickableBoundingBoxMaxCornerPosition);

		const bool isHovered = textClickableBoundingBox.Contains(ImGui::GetIO().MousePos);
		// NOTE: 0 for left mouse button
		const bool isClicked = isHovered && ImGui::IsMouseClicked(0);

		if (isClicked && !!dropDownMenuItem.OnClick)
		{
			dropDownMenuItem.OnClick();
		}

		if (isHovered)
		{
			if (!dropDownMenuItem.bgColorHovered.IsEmpty())
			{
				ImU32 bgColorHovered = ToImU32(dropDownMenuItem.bgColorHovered);
				foregroundDrawList->AddRectFilled(
					textClickableBoundingBoxMinCornerPosition,
					textClickableBoundingBoxMaxCornerPosition,
					bgColorHovered,
					0.0f
				);

				foregroundDrawList->AddText(
					centeredTextPosition,
					textColor,
					dropDownMenuItem.text.c_str()
				);
			}

			if (!dropDownMenuItem.textColorHovered.IsEmpty())
			{
				ImU32 textColorHovered = ToImU32(dropDownMenuItem.textColorHovered);
				foregroundDrawList->AddText(
					centeredTextPosition,
					textColorHovered,
					dropDownMenuItem.text.c_str()
				);
			}

			if (!!dropDownMenuItem.OnHover)
			{
				dropDownMenuItem.OnHover();
			}
		}

		// Sets next drop down menu item y coordinate
		textClickableBoundingBoxMinCornerPosition.y += textClickableBoundingBoxHeight;
	}
}

void Gui::DrawImage(const Image& image) const
{
	ImagePositioned imagePositioned = {};
	imagePositioned.image = image;
	imagePositioned.position = ToVector2(ImGui::GetCursorScreenPos());
	DrawImagePositioned(imagePositioned);
}

void Gui::DrawImageButton(const ImageButton& imageButton) const
{
	Image imageButtonImage = imageButton.image;

	ImGui::InvisibleButton(imageButton.id.c_str(), ToImVec2(imageButton.image.size));
	if (ImGui::IsItemClicked())
	{
		imageButton.OnClick();
	}

	if (ImGui::IsItemHovered())
	{
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		if (!imageButton.tintColorHovered.IsEmpty())
		{
			imageButtonImage.tintColor = imageButton.tintColorHovered;
		}
	}

	ImagePositioned imagePositioned = {};
	imagePositioned.image = imageButtonImage;
	// NOTE: position image to bounding box min position
	imagePositioned.position = ToVector2(ImGui::GetItemRectMin());
	DrawImagePositioned(imagePositioned);
}

void Gui::DrawModal(const Modal& modal) const
{
	ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(modal.options);
	windowFlags |= ToImGuiWindowFlags(modal.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(modal.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, modal.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ToImVec4(modal.bgColor.ToVector4()));
	const int scrollbarColorsCount = PushScrollbarColors(modal.scrollbar);

	if (!modal.backdropColor.IsEmpty())
	{
		ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ToImVec4(modal.backdropColor.ToVector4()));
	}

	ImGui::SetNextWindowSize(ToImVec2(modal.size));
	if (ImGui::BeginPopupModal(modal.id.c_str(), nullptr, windowFlags))
	{
		DrawContainer(modal.headerContainer);
		DrawContainer(modal.bodyContainer);

		ImGui::EndPopup();
	}

	ImGui::PopStyleVar(2);
	ImGui::PopStyleColor(1);
	ImGui::PopStyleColor(scrollbarColorsCount);

	if (!modal.backdropColor.IsEmpty())
	{
		ImGui::PopStyleColor(1);
	}
}

void Gui::DrawNode(const Node& node) const
{
	if (ImGui::TreeNode(node.name.c_str()))
	{
		node.DrawContent();
		ImGui::TreePop();
	}
}

void Gui::DrawText(const Text& text) const
{
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(text.color.ToVector4()));
	PushTextFont(text);

	ImGui::TextUnformatted(text.value.c_str());

	ImGui::PopStyleColor(1);
	// NOTE: Must always pop when using PushTextFont()
	ImGui::PopFont();
}

void Gui::DrawTextWrapped(const Text& text) const
{
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(text.color.ToVector4()));
	PushTextFont(text);

	ImGui::TextWrapped("%s", text.value.c_str());

	ImGui::PopStyleColor(1);
	// NOTE: Must always pop when using PushTextFont()
	ImGui::PopFont();
}

void Gui::DrawTextInputMultiline(std::string& value, const TextInputMultiline& textInputMultiline) const
{
	PushTextInputStyles(textInputMultiline.textInput);

	// NOTE: ## prefix tells ImGui to use the string for internal id generation but not to display it as a visible label
	const std::string id = "##" + textInputMultiline.textInput.id;
	ImGui::InputTextMultiline(id.c_str(), &value, ToImVec2(textInputMultiline.size));
	if (ImGui::IsItemClicked() && !!textInputMultiline.textInput.OnClick)
	{
		textInputMultiline.textInput.OnClick();
	}

	// Draws placeholder on top of Text input multiline
	if (!textInputMultiline.textInput.placeholder.text.empty() && value.size() == 0)
	{
		DrawPlaceholder(textInputMultiline.textInput.placeholder);
	}

	PopTextInputStyles();
}

void Gui::DrawTextInputSingleline(std::string& value, const TextInputSingleline& textInputSingleline) const
{
	PushTextInputStyles(textInputSingleline.textInput);
	ImGui::PushItemWidth(textInputSingleline.width);

	// NOTE: ## prefix tells ImGui to use the string for internal id generation but not to display it as a visible label
	const std::string id = "##" + textInputSingleline.textInput.id;
	ImGui::InputText(id.c_str(), &value);
	if (ImGui::IsItemClicked() && !!textInputSingleline.textInput.OnClick)
	{
		textInputSingleline.textInput.OnClick();
	}

	// Draws placeholder on top of Text input singleline
	if (!textInputSingleline.textInput.placeholder.text.empty() && value.size() == 0)
	{
		DrawPlaceholder(textInputSingleline.textInput.placeholder);
	}

	PopTextInputStyles();
	ImGui::PopItemWidth();
}

void Gui::DrawTreeNode(const TreeNode& rootTreeNode) const
{
	if (ImGui::TreeNode(rootTreeNode.name.c_str()))
	{
		for (const TreeNode& child : rootTreeNode.children)
		{
			DrawTreeNode(child);
		}
		ImGui::TreePop();
	}
}

void Gui::DrawWindow(const Window& window) const
{
	bool isOpen = true;

	ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(window.options);
	windowFlags |= ToImGuiWindowFlags(window.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(window.padding));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ToImVec4(window.bgColor.ToVector4()));
	const int scrollbarColorsCount = PushScrollbarColors(window.scrollbar);

	ImGui::SetNextWindowPos(ToImVec2(window.position));
	ImGui::SetNextWindowSize(ToImVec2(window.size));
	if (ImGui::Begin(window.name.c_str(), &isOpen, windowFlags))
	{
		window.DrawContent();
	}
	ImGui::End();

	ImGui::PopStyleVar(1);
	ImGui::PopStyleColor(1);
	ImGui::PopStyleColor(scrollbarColorsCount);
}

/**
 * NOTES:
 * 	- Raw elements
 * 	- Those elements are drawn on the foreground without being clipped to any parent elements
 * 	- They will always be drawn on top of any other elements
 */
void Gui::DrawRawText(const RawText& rawText) const
{
	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();

	ImU32 color = ToImU32(rawText.color);

	foregroundDrawList->AddText(
		ToImVec2(rawText.position),
		color,
		rawText.value.c_str()
	);
}

void Gui::DrawRawWindow(const RawWindow& rawWindow) const
{
	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();

	ImU32 bgColor = ToImU32(rawWindow.bgColor);

	foregroundDrawList->AddRectFilled(
		ToImVec2(rawWindow.minCornerPosition),
		ToImVec2(rawWindow.maxCornerPosition),
		bgColor,
		rawWindow.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);

	rawWindow.DrawContent();
}

// Modal helpers
bool Gui::AreAnyModalsOpen() const
{
	return !m_openModalIds.empty();
}

void Gui::OpenModal(const std::string& id)
{
	ImGui::OpenPopup(id.c_str());
	m_openModalIds.insert(id);
}

void Gui::CloseModal(const std::string& id)
{
	ImGui::CloseCurrentPopup();
	m_openModalIds.erase(id);
}

// position helpers
void Gui::AlignCenter(Vector2 elementSize) const
{
	const Vector2 availableSpace = GetAvailableSpace();
	const Vector2 offset = (availableSpace - elementSize) * 0.5f;
	SetPosition(GetPosition() + offset);
}

void Gui::AlignCenterX(float elementWidth) const
{
	const Vector2 availableSpace = GetAvailableSpace();
	const float offsetX = (availableSpace.x - elementWidth) * 0.5f;
	SetPositionX(GetPositionX() + offsetX);
}

void Gui::AlignCenterY(float elementHeight) const
{
	const Vector2 availableSpace = GetAvailableSpace();
	const float offsetY = (availableSpace.y - elementHeight) * 0.5f;
	SetPositionY(GetPositionY() + offsetY);
}

void Gui::DisplayInline() const
{
	ImGui::SameLine();
}

void Gui::ScrollToY(float y) const
{
	ImGui::SetScrollHereY(y);
}

void Gui::ScrollToX(float x) const
{
	ImGui::SetScrollHereX(x);
}

float Gui::GetScrollPositionY() const
{
	return ImGui::GetScrollY();
}

float Gui::GetScrollPositionX() const
{
	return ImGui::GetScrollX();
}

float Gui::GetMaxScrollPositionY() const
{
	return ImGui::GetScrollMaxY();
}

float Gui::GetMaxScrollPositionX() const
{
	return ImGui::GetScrollMaxX();
}

Vector2 Gui::GetPosition() const
{
	return ToVector2(ImGui::GetCursorPos());
}

float Gui::GetPositionX() const
{
	return ImGui::GetCursorPosX();
}

float Gui::GetPositionY() const
{
	return ImGui::GetCursorPosY();
}

void Gui::SetPosition(Vector2 position) const
{
	ImGui::SetCursorPos(ToImVec2(position));
}

void Gui::SetPositionX(float x) const
{
	ImGui::SetCursorPosX(x);
}

void Gui::SetPositionY(float y) const
{
	ImGui::SetCursorPosY(y);
}

// Dimension helpers
Vector2 Gui::GetAvailableSpace() const
{
	return ToVector2(ImGui::GetContentRegionAvail());
}

Vector2 Gui::GetParentContainerPaddingSize() const
{
	return ToVector2(ImGui::GetStyle().WindowPadding);
}

float Gui::GetTextInputSinglelineHeight() const
{
	return ImGui::GetFontSize() + ImGui::GetFrameHeight();
}

Vector2 Gui::GetTextSize(const std::string& text) const
{
	return ToVector2(ImGui::CalcTextSize(text.c_str()));
}

Vector2 Gui::GetTextSize(const Text& text) const
{
	PushTextFont(text);

	ImVec2 textSize = ImGui::CalcTextSize(text.value.c_str());

	// NOTE: Must always pop when using PushTextFont()
	ImGui::PopFont();

	return ToVector2(textSize);
}

Vector2 Gui::GetViewportSize() const
{
	return ToVector2(ImGui::GetIO().DisplaySize);
}

// Config helpers
float Gui::GetDeltaTime() const
{
	return ImGui::GetIO().DeltaTime;
}

std::string Gui::ConvertInitResultToString(InitResult initResult) const
{
	switch (initResult)
	{
		case InitResult::OK:
			return "OK";

		case InitResult::FONT_NOT_FOUND:
			return "FONT NOT FOUND";

		case InitResult::GLFW_BACKEND_FAILED:
			return "GLFW BACKEND FAILED";

		case InitResult::OPENGL_BACKEND_FAILED:
			return "OPENGL BACKEND FAILED";

		default:
			return "Unknown init result";
	}
}

// ***********
// * PRIVATE *
// ***********
void Gui::DrawImagePositioned(const ImagePositioned& imagePositioned) const
{
	// NOTE: Uses window drawlist instead of foreground drawlist to avoid image being visible when scrolling out of sight
	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

	ImVec2 size = ImVec2(imagePositioned.position.x + imagePositioned.image.size.x, imagePositioned.position.y + imagePositioned.image.size.y);
	ImVec2 uvPositionStart = ImVec2(0.0f, 0.0f);
	ImVec2 uvPositionEnd = ImVec2(1.0f, 1.0f);
	ImU32 tintColor = ToImU32(imagePositioned.image.tintColor);

	windowDrawList->AddImageRounded(
		imagePositioned.image.textureId,
		ToImVec2(imagePositioned.position),
		size,
		uvPositionStart,
		uvPositionEnd,
		tintColor,
		imagePositioned.image.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);
}

void Gui::DrawPlaceholder(const Placeholder& placeholder) const
{
	ImGuiStyle& style = ImGui::GetStyle();
	ImVec2 framePadding = style.FramePadding;

	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();
	ImVec2 boundingBoxMinPosition = ImGui::GetItemRectMin();

	ImVec2 placeholderPosition(
		boundingBoxMinPosition.x + framePadding.x,
		boundingBoxMinPosition.y + framePadding.y
	);
	ImU32 placeholderColor = ToImU32(placeholder.color);

	foregroundDrawList->AddText(placeholderPosition, placeholderColor, placeholder.text.c_str());
}

void Gui::PopTextInputStyles() const
{
	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(3);
}

void Gui::PushTextFont(const Text& text) const
{
	/**
	 * NOTES:
	 * 	- nullptr keeps the current font (regular font loaded first in Init())
	 * 	- 0.0f keeps the current size
	 * 	- Pushing both unchanged is valid so the push is unconditional and the caller always pops
	 * 	- ImGui 1.92+ caches each font and size once
	 */
	ImFont* font = text.weight == FontWeight::BOLD ? m_boldFont : nullptr;
	const float height = text.height != UNSET ? text.height : 0.0f;
	ImGui::PushFont(font, height);
}

void Gui::PushTextInputStyles(const TextInput& textInput) const
{
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, textInput.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ToImVec2(textInput.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, textInput.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_FrameBg, ToImVec4(textInput.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(textInput.textColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(textInput.border.color.ToVector4()));
}

int Gui::PushScrollbarColors(const Scrollbar& scrollbar) const
{
	// NOTE: Nothing drawn when DISABLED and both are needed or ImGui's style colors stay
	if (scrollbar.mode == ScrollbarMode::DISABLED || scrollbar.color.IsEmpty() || scrollbar.hoveredColor.IsEmpty())
	{
		return 0;
	}

	// NOTE: Transparent track so only the grab shows over the element's background
	ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ToImVec4(scrollbar.color.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ToImVec4(scrollbar.hoveredColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, ToImVec4(scrollbar.hoveredColor.ToVector4()));

	// NOTE: One per push above
	return 4;
}

ImGuiWindowFlags Gui::ToImGuiWindowFlags(const WindowOptions& windowOptions) const
{
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_None;
	if (!windowOptions.canSaveSettings)
	{
		windowFlags |= ImGuiWindowFlags_NoSavedSettings;
	}

	if (!windowOptions.isTitlebarVisible)
	{
		windowFlags |= ImGuiWindowFlags_NoTitleBar;
	}

	if (!windowOptions.isResizable)
	{
		windowFlags |= ImGuiWindowFlags_NoResize;
	}

	if (!windowOptions.isCollapsible)
	{
		windowFlags |= ImGuiWindowFlags_NoCollapse;
	}

	if (!windowOptions.isMovable)
	{
		windowFlags |= ImGuiWindowFlags_NoMove;
	}

	return windowFlags;
}

ImGuiWindowFlags Gui::ToImGuiWindowFlags(ScrollbarMode scrollbarMode) const
{
	switch (scrollbarMode)
	{
		case ScrollbarMode::AUTO:
			return ImGuiWindowFlags_None;

		case ScrollbarMode::DISABLED:
			return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

		default:
			return ImGuiWindowFlags_None;
	}
}

ImU32 Gui::ToImU32(const Rgba& color) const
{
	return IM_COL32(color.r, color.g, color.b, color.a);
}

Vector2 Gui::ToVector2(const ImVec2& imguiVec2) const
{
	return Vector2(imguiVec2.x, imguiVec2.y);
}

Vector4 Gui::ToVector4(const ImVec4& imguiVec4) const
{
	return Vector4(imguiVec4.x, imguiVec4.y, imguiVec4.z, imguiVec4.w);
}

ImVec2 Gui::ToImVec2(const Vector2& vector2) const
{
	return ImVec2(vector2.x, vector2.y);
}

ImVec4 Gui::ToImVec4(const Vector4& vector4) const
{
	return ImVec4(vector4.x, vector4.y, vector4.z, vector4.w);
}
