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
Gui::InitResult Gui::Init(GLFWwindow* glfwWindow, float fontSize)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	const ImFont* regularFont = io.Fonts->AddFontFromFileTTF("../../assets/Lato-Regular.ttf");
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
	// NOTE: ImGui uses 13px when no size is set
	ImGui::GetStyle().FontSizeBase = fontSize;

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
	IM_ASSERT(!button.bgColor.IsEmpty() && "Button bgColor is not set");
	IM_ASSERT(!button.textColor.IsEmpty() && "Button textColor is not set");
	IM_ASSERT((button.border.height == 0.0f || !button.border.color.IsEmpty()) && "Button border color is not set");

	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, button.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ToImVec2(button.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, button.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(button.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(button.textColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(button.border.color.ToVector4()));
	PushTextFont(button.font);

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

	ImGui::Button(button.label.c_str(), ToImVec2(button.size));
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
	PopTextFont();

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
	IM_ASSERT(!circle.color.IsEmpty() && "Circle color is not set");
	IM_ASSERT((circle.border.height == 0.0f || !circle.border.color.IsEmpty()) && "Circle border color is not set");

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

	// NOTE: The ring is drawn inside the diameter so the circle keeps its size and position
	if (circle.border.height > 0.0f)
	{
		const ImU32 borderColor = ToImU32(circle.border.color);
		windowDrawList->AddCircleFilled(center, radius, borderColor);
	}

	windowDrawList->AddCircleFilled(center, radius - circle.border.height, color);
}

void Gui::DrawContainer(const Container& container) const
{
	IM_ASSERT(!container.bgColor.IsEmpty() && "Container bgColor is not set");
	IM_ASSERT((container.border.height == 0.0f || !container.border.color.IsEmpty()) && "Container border color is not set");

	ImGuiChildFlags childFlags = ImGuiChildFlags_AlwaysUseWindowPadding;
	if (container.isAutoResizableY)
	{
		childFlags |= ImGuiChildFlags_AutoResizeY;
	}

	if (container.isAutoResizableX)
	{
		childFlags |= ImGuiChildFlags_AutoResizeX;
	}

	if (container.border.height > 0.0f)
	{
		childFlags |= ImGuiChildFlags_Borders;
	}

	const ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(container.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, container.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(container.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, container.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ToImVec4(container.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(container.border.color.ToVector4()));
	PushScrollbarStyles(container.scrollbar);

	if (container.scrollY != UNSET)
	{
		ImGui::SetNextWindowScroll(ImVec2(IMGUI_SCROLL_UNCHANGED, container.scrollY));
	}

	if (ImGui::BeginChild(container.id.c_str(), ToImVec2(container.size), childFlags, windowFlags))
	{
		/**
		 * NOTES:
		 * 	- Pushed inside the child so it only spaces the items drawn in it
		 * 	- Popped before EndChild() because EndChild() places the container itself with its parent's spacing
		 */
		PushItemSpacing(container.itemSpacing);

		/**
		 * NOTES:
		 * 	- Draws rectangle on top of background container when is hovered
		 * 	- Uses the container's drawn rect so an auto-resizable container gets its real size
		 * 	- Stays inside the border and its corner rounding shrinks by the border height like an image's border
		 */
		const bool isHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
		if (isHovered && !container.bgColorHovered.IsEmpty())
		{
			ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

			const ImVec2 windowPosition = ImGui::GetWindowPos();
			const ImVec2 windowSize = ImGui::GetWindowSize();
			const float borderHeight = container.border.height;

			const ImVec2 bgMinCorner = ImVec2(
				windowPosition.x + borderHeight,
				windowPosition.y + borderHeight
			);
			const ImVec2 bgMaxCorner = ImVec2(
				windowPosition.x + windowSize.x - borderHeight,
				windowPosition.y + windowSize.y - borderHeight
			);
			const float bgCornerRounding = ImMax(0.0f, container.cornerRounding - borderHeight);
			const ImU32 bgColorHovered = ToImU32(container.bgColorHovered);

			windowDrawList->AddRectFilled(
				bgMinCorner,
				bgMaxCorner,
				bgColorHovered,
				bgCornerRounding
			);
		}

		if (isHovered && !!container.OnHover)
		{
			container.OnHover();
		}

		Container::State state = {};
		state.isHovered = isHovered;
		container.DrawContent(state);

		// NOTE: Popped after DrawContent() so every item in the container gets the spacing
		PopItemSpacing(container.itemSpacing);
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
	PopScrollbarStyles(container.scrollbar);
}

void Gui::DrawDivider(const Divider& divider) const
{
	IM_ASSERT(!divider.color.IsEmpty() && "Divider color is not set");

	const bool isVertical = divider.orientation == Divider::Orientation::VERTICAL;
	const float windowLength = isVertical ? ImGui::GetWindowHeight() : ImGui::GetWindowWidth();
	const float length = divider.length != UNSET ? divider.length : windowLength;

	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();
	const ImVec2 lineStartPosition = ImGui::GetCursorScreenPos();
	const ImVec2 lineEndPosition = isVertical
		? ImVec2(lineStartPosition.x, lineStartPosition.y + length)
		: ImVec2(lineStartPosition.x + length, lineStartPosition.y);
	const ImU32 color = ToImU32(divider.color);

	windowDrawList->AddLine(lineStartPosition, lineEndPosition, color, divider.height);
}

void Gui::DrawDropDownMenu(const DropDownMenu& dropDownMenu) const
{
	IM_ASSERT(!dropDownMenu.bgColor.IsEmpty() && "DropDownMenu bgColor is not set");
	IM_ASSERT((dropDownMenu.border.height == 0.0f || !dropDownMenu.border.color.IsEmpty()) && "DropDownMenu border color is not set");

	const ImVec2 triggerElementBoundingBoxMinCorner = ImGui::GetItemRectMin();
	const ImVec2 triggerElementBoundingBoxMaxCorner = ImGui::GetItemRectMax();

	// Gets drop down menu inner rect (content rect) corners
	const float itemsCount = static_cast<float>(dropDownMenu.items.size());
	const ImVec2 minCorner = ImVec2(
		triggerElementBoundingBoxMinCorner.x + dropDownMenu.outerPadding.x + dropDownMenu.originOffset.x,
		triggerElementBoundingBoxMaxCorner.y + dropDownMenu.outerPadding.y + dropDownMenu.originOffset.y
	);
	const ImVec2 maxCorner = ImVec2(
		minCorner.x + dropDownMenu.size.x + (dropDownMenu.itemPadding.x * 2.0f),
		minCorner.y + dropDownMenu.size.y + (dropDownMenu.itemPadding.y * 2.0f * itemsCount)
	);

	/**
	 * NOTES:
	 * 	- Gets drop down menu outer rect (padding rect) corners
	 * 	- Used to apply padding outside of content rect
	 */
	const ImVec2 outerPaddedMinCorner = ImVec2(
		minCorner.x - dropDownMenu.outerPadding.x,
		minCorner.y - dropDownMenu.outerPadding.y
	);
	const ImVec2 outerPaddedMaxCorner = ImVec2(
		maxCorner.x + dropDownMenu.outerPadding.x,
		maxCorner.y + dropDownMenu.outerPadding.y
	);

	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();

	const ImU32 bgColor = ToImU32(dropDownMenu.bgColor);

	// Draws drop down menu outer rect (outer padding rect)
	foregroundDrawList->AddRectFilled(
		outerPaddedMinCorner,
		outerPaddedMaxCorner,
		bgColor,
		dropDownMenu.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);

	// Draws drop down menu border
	if (dropDownMenu.border.height > 0.0f)
	{
		const ImU32 borderColor = ToImU32(dropDownMenu.border.color);
		foregroundDrawList->AddRect(
			outerPaddedMinCorner,
			outerPaddedMaxCorner,
			borderColor,
			dropDownMenu.cornerRounding,
			ImDrawFlags_RoundCornersAll,
			dropDownMenu.border.height
		);
	}

	/**
	 * NOTES:
	 * 	- Draws drop down menu items
	 * 	- Bounding box stays inside the content rect so the hover rect sits inside the outer padding
	 */
	ImVec2 textClickableBoundingBoxMinCorner = minCorner;
	for (const DropDownMenu::Item& dropDownMenuItem : dropDownMenu.items)
	{
		IM_ASSERT(!dropDownMenuItem.textColor.IsEmpty() && "DropDownMenuItem textColor is not set");

		// Draws centered text
		const ImVec2 centeredTextPosition = ImVec2(
			textClickableBoundingBoxMinCorner.x + dropDownMenu.itemPadding.x,
			textClickableBoundingBoxMinCorner.y + dropDownMenu.itemPadding.y
		);
		const ImU32 textColor = ToImU32(dropDownMenuItem.textColor);
		foregroundDrawList->AddText(
			centeredTextPosition,
			textColor,
			dropDownMenuItem.text.c_str()
		);

		// Draws rect bounding box for click and hover events
		const ImVec2 textSize = ImGui::CalcTextSize(dropDownMenuItem.text.c_str());
		const float textClickableBoundingBoxHeight = textSize.y + (dropDownMenu.itemPadding.y * 2.0f);
		// NOTE: Bounding box is not applied on the border
		const ImVec2 textClickableBoundingBoxMaxCorner = ImVec2(
			maxCorner.x,
			textClickableBoundingBoxMinCorner.y + textClickableBoundingBoxHeight
		);
		const ImRect textClickableBoundingBox(textClickableBoundingBoxMinCorner, textClickableBoundingBoxMaxCorner);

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
				const ImU32 bgColorHovered = ToImU32(dropDownMenuItem.bgColorHovered);
				foregroundDrawList->AddRectFilled(
					textClickableBoundingBoxMinCorner,
					textClickableBoundingBoxMaxCorner,
					bgColorHovered,
					dropDownMenu.itemCornerRounding
				);

				foregroundDrawList->AddText(
					centeredTextPosition,
					textColor,
					dropDownMenuItem.text.c_str()
				);
			}

			if (!dropDownMenuItem.textColorHovered.IsEmpty())
			{
				const ImU32 textColorHovered = ToImU32(dropDownMenuItem.textColorHovered);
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
		textClickableBoundingBoxMinCorner.y += textClickableBoundingBoxHeight;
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
	IM_ASSERT((imageButton.borderHovered.height == 0.0f || !imageButton.borderHovered.color.IsEmpty()) && "ImageButton borderHovered color is not set");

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

		if (imageButton.borderHovered.height > 0.0f)
		{
			imageButtonImage.border = imageButton.borderHovered;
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
	IM_ASSERT(!modal.bgColor.IsEmpty() && "Modal bgColor is not set");
	IM_ASSERT((modal.border.height == 0.0f || !modal.border.color.IsEmpty()) && "Modal border color is not set");

	ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(modal.options);
	windowFlags |= ToImGuiWindowFlags(modal.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, modal.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(modal.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, modal.cornerRounding);
	// NOTE: ImGui draws popup backgrounds (modal included) with PopupBg (not WindowBg)
	ImGui::PushStyleColor(ImGuiCol_PopupBg, ToImVec4(modal.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(modal.border.color.ToVector4()));
	PushScrollbarStyles(modal.scrollbar);

	if (!modal.backdropColor.IsEmpty())
	{
		ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ToImVec4(modal.backdropColor.ToVector4()));
	}

	/**
	 * NOTES:
	 * 	- An UNSET axis is placed at th viewport center with a pivot of 0.5 so the modal is centered on it
	 * 	- Set every frame so a centered modal stays centered when the window is resized
	 */
	const ImVec2 viewportCenter = ImGui::GetMainViewport()->GetCenter();
	const float positionX = modal.position.x != UNSET ? modal.position.x : viewportCenter.x;
	const float positionY = modal.position.y != UNSET ? modal.position.y : viewportCenter.y;
	const ImVec2 position = ImVec2(positionX, positionY);

	const float pivotX = modal.position.x != UNSET ? 0.0f : 0.5f;
	const float pivotY = modal.position.y != UNSET ? 0.0f : 0.5f;
	const ImVec2 pivot = ImVec2(pivotX, pivotY);

	ImGui::SetNextWindowPos(position, ImGuiCond_Always, pivot);
	ImGui::SetNextWindowSize(ToImVec2(modal.size));
	if (ImGui::BeginPopupModal(modal.id.c_str(), nullptr, windowFlags))
	{
		// NOTE: Pushed inside the popup so it only spaces the header and the body
		PushItemSpacing(modal.itemSpacing);

		DrawContainer(modal.headerContainer);
		DrawContainer(modal.bodyContainer);

		// NOTE: Popped after drawing header and body so every item in the popup gets the spacing
		PopItemSpacing(modal.itemSpacing);

		ImGui::EndPopup();
	}

	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(2);
	PopScrollbarStyles(modal.scrollbar);

	if (!modal.backdropColor.IsEmpty())
	{
		ImGui::PopStyleColor(1);
	}
}

void Gui::DrawNode(const Node& node) const
{
	IM_ASSERT(!node.textColor.IsEmpty() && "Node textColor is not set");

	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(node.textColor.ToVector4()));
	if (!node.bgColorHovered.IsEmpty())
	{
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ToImVec4(node.bgColorHovered.ToVector4()));
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, ToImVec4(node.bgColorHovered.ToVector4()));
	}

	const bool isOpen = ImGui::TreeNode(node.name.c_str());

	if (!node.bgColorHovered.IsEmpty())
	{
		ImGui::PopStyleColor(2);
	}
	ImGui::PopStyleColor();

	if (!isOpen)
	{
		return;
	}

	node.DrawContent();
	ImGui::TreePop();
}

void Gui::DrawText(const Text& text) const
{
	IM_ASSERT(!text.color.IsEmpty() && "Text color is not set");

	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(text.color.ToVector4()));
	PushTextFont(text.font);

	ImGui::TextUnformatted(text.value.c_str());

	ImGui::PopStyleColor(1);
	PopTextFont();
}

void Gui::DrawTextWrapped(const TextWrapped& textWrapped) const
{
	const Text& text = textWrapped.text;
	IM_ASSERT(!text.color.IsEmpty() && "TextWrapped text color is not set");

	PushTextFont(text.font);

	ImFont* font = ImGui::GetFont();
	const float fontSize = ImGui::GetFontSize();
	const float lineHeight = textWrapped.lineHeight != UNSET ? textWrapped.lineHeight : fontSize;
	// NOTE: The text is centered in its line like CSS line-height
	const float lineTextOffsetY = (lineHeight - fontSize) * 0.5f;
	const float wrapWidth = GetAvailableSpace().x;
	const ImVec2 position = ImGui::GetCursorScreenPos();
	const ImU32 color = ToImU32(text.color);

	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

	const char* lineStart = text.value.c_str();
	const char* textEnd = lineStart + text.value.size();
	float linesHeight = 0.0f;
	while (lineStart < textEnd)
	{
		// NOTE: Ends after the last word that fits or at a line break
		const char* lineEnd = font->CalcWordWrapPosition(fontSize, lineStart, textEnd, wrapWidth);

		const ImVec2 linePosition = ImVec2(position.x, position.y + linesHeight + lineTextOffsetY);
		windowDrawList->AddText(font, fontSize, linePosition, color, lineStart, lineEnd);
		linesHeight += lineHeight;

		// NOTE: Skips the spaces and the line break the next line would start with
		lineStart = ImTextCalcWordWrapNextLineStart(lineEnd, textEnd);
	}

	// NOTE:  Takes the lines space like ImGui::TextWrapped() did because the draw list does not move the cursor
	ImGui::Dummy(ImVec2(wrapWidth, linesHeight));

	PopTextFont();
}

void Gui::DrawTextInputMultiline(std::string& value, const TextInputMultiline& textInputMultiline) const
{
	PushTextInputStyles(textInputMultiline.textInput);

	// NOTE: ## prefix tells ImGui to use the string for internal id generation but not to display it as a visible label
	const std::string id = "##" + textInputMultiline.textInput.id;
	/**
	 * NOTES:
	 * 	- ImGui has no std::string version of a multiline input with a placeholder
	 * 	- ResizeTextInputValue() grows the string while ImGui writes into it
	 * 	- The buffer size counts the terminating zero
	 */
	ImGui::InputTextEx(
		id.c_str(),
		textInputMultiline.textInput.placeholder.text.c_str(),
		value.data(),
		static_cast<int>(value.capacity()) + 1,
		ToImVec2(textInputMultiline.size),
		ImGuiInputTextFlags_Multiline | ImGuiInputTextFlags_CallbackResize,
		ResizeTextInputValue,
		&value
	);

	if (ImGui::IsItemClicked() && !!textInputMultiline.textInput.OnClick)
	{
		textInputMultiline.textInput.OnClick();
	}

	PopTextInputStyles();
}

void Gui::DrawTextInputSingleline(std::string& value, const TextInputSingleline& textInputSingleline) const
{
	PushTextInputStyles(textInputSingleline.textInput);
	ImGui::PushItemWidth(textInputSingleline.width);

	// NOTE: ## prefix tells ImGui to use the string for internal id generation but not to display it as a visible label
	const std::string id = "##" + textInputSingleline.textInput.id;
	ImGui::InputTextWithHint(id.c_str(), textInputSingleline.textInput.placeholder.text.c_str(), &value);

	if (ImGui::IsItemClicked() && !!textInputSingleline.textInput.OnClick)
	{
		textInputSingleline.textInput.OnClick();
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
	IM_ASSERT(!window.bgColor.IsEmpty() && "Window bgColor is not set");

	bool isOpen = true;

	ImGuiWindowFlags windowFlags = ToImGuiWindowFlags(window.options);
	windowFlags |= ToImGuiWindowFlags(window.scrollbar.mode);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ToImVec2(window.padding));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ToImVec4(window.bgColor.ToVector4()));
	PushScrollbarStyles(window.scrollbar);

	ImGui::SetNextWindowPos(ToImVec2(window.position));
	ImGui::SetNextWindowSize(ToImVec2(window.size));
	if (ImGui::Begin(window.name.c_str(), &isOpen, windowFlags))
	{
		window.DrawContent();
	}
	ImGui::End();

	ImGui::PopStyleVar(1);
	ImGui::PopStyleColor(1);
	PopScrollbarStyles(window.scrollbar);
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

	const ImU32 color = ToImU32(rawText.color);

	foregroundDrawList->AddText(
		ToImVec2(rawText.position),
		color,
		rawText.value.c_str()
	);
}

void Gui::DrawRawWindow(const RawWindow& rawWindow) const
{
	ImDrawList* foregroundDrawList = ImGui::GetForegroundDrawList();

	const ImU32 bgColor = ToImU32(rawWindow.bgColor);

	foregroundDrawList->AddRectFilled(
		ToImVec2(rawWindow.minCorner),
		ToImVec2(rawWindow.maxCorner),
		bgColor,
		rawWindow.cornerRounding,
		ImDrawFlags_RoundCornersAll
	);

	rawWindow.DrawContent();
}

// Modal helpers
void Gui::OpenModal(const std::string& id) const
{
	ImGui::OpenPopup(id.c_str());
}

void Gui::CloseModal() const
{
	ImGui::CloseCurrentPopup();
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

void Gui::DisplayInline(float spacing) const
{
	ImGui::SameLine(0.0f, spacing);
}

void Gui::ScrollToY(float centerYRatio) const
{
	ImGui::SetScrollHereY(centerYRatio);
}

void Gui::ScrollToX(float centerXRatio) const
{
	ImGui::SetScrollHereX(centerXRatio);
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

Vector2 Gui::GetTextSize(const std::string& text, const Font& font) const
{
	PushTextFont(font);
	const Vector2 textSize = GetTextSize(text);
	PopTextFont();

	return textSize;
}

Vector2 Gui::GetTextSize(const Text& text) const
{
	return GetTextSize(text.value, text.font);
}

Vector2 Gui::GetViewportSize() const
{
	return ToVector2(ImGui::GetIO().DisplaySize);
}

// Clipboard helpers
void Gui::CopyToClipboard(const std::string& text) const
{
	ImGui::SetClipboardText(text.c_str());
}

// Keyboard helpers
bool Gui::IsShortcutPressed(Key key) const
{
	// NOTE: ImGui reads Ctrl as Cmd on MacOS
	return ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ToImGuiKey(key));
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
	IM_ASSERT((imagePositioned.image.border.height == 0.0f || !imagePositioned.image.border.color.IsEmpty()) && "Image border color is not set");

	// NOTE: Uses window drawlist instead of foreground drawlist to avoid image being visible when scrolling out of sight
	ImDrawList* windowDrawList = ImGui::GetWindowDrawList();

	const float borderHeight = imagePositioned.image.border.height;
	const float borderRounding = imagePositioned.image.cornerRounding;
	const ImVec2 borderMinCorner = ToImVec2(imagePositioned.position);
	const ImVec2 borderMaxCorner = ImVec2(imagePositioned.position.x + imagePositioned.image.size.x, imagePositioned.position.y + imagePositioned.image.size.y);

	// NOTE: The border is a filled rect drawn behind the image
	if (borderHeight > 0.0f)
	{
		const ImU32 borderColor = ToImU32(imagePositioned.image.border.color);
		windowDrawList->AddRectFilled(
			borderMinCorner,
			borderMaxCorner,
			borderColor,
			borderRounding,
			ImDrawFlags_RoundCornersAll
		);
	}

	/**
	 * NOTES:
	 * 	- The image is shrunk by the border height so the border shows around it
	 * 	- With no border the height is 0.0f and the image keeps its full size
	 */
	const ImVec2 imageMinCorner = ImVec2(borderMinCorner.x + borderHeight, borderMinCorner.y + borderHeight);
	const ImVec2 imageMaxCorner = ImVec2(borderMaxCorner.x - borderHeight, borderMaxCorner.y - borderHeight);
	// NOTE: The rounding is reduced by the border height so the image corners follow the inner edge of the border
	const float imageCornerRounding = ImMax(0.0f, borderRounding - borderHeight);
	const ImVec2 uvPositionStart = ImVec2(0.0f, 0.0f);
	const ImVec2 uvPositionEnd = ImVec2(1.0f, 1.0f);
	const ImU32 tintColor = ToImU32(imagePositioned.image.tintColor);

	windowDrawList->AddImageRounded(
		imagePositioned.image.textureId,
		imageMinCorner,
		imageMaxCorner,
		uvPositionStart,
		uvPositionEnd,
		tintColor,
		imageCornerRounding,
		ImDrawFlags_RoundCornersAll
	);
}

void Gui::PopItemSpacing(const Vector2& itemSpacing) const
{
	// NOTE: Same condition as PushItemSpacing()
	const bool hasItemSpacing = itemSpacing.x != UNSET || itemSpacing.y != UNSET;
	if (!hasItemSpacing)
	{
		return;
	}

	ImGui::PopStyleVar(1);
}

void Gui::PopScrollbarStyles(const Scrollbar& scrollbar) const
{
	// NOTE: Same condition as PushScrollbarStyles()
	if (scrollbar.mode == Scrollbar::Mode::DISABLED)
	{
		return;
	}

	if (scrollbar.width != UNSET)
	{
		ImGui::PopStyleVar(1);
	}

	// NOTE: Both colors are needed or ImGui's style colors stay
	const bool hasColors = !scrollbar.color.IsEmpty() && !scrollbar.colorHovered.IsEmpty();
	if (hasColors)
	{
		ImGui::PopStyleColor(4);
	}
}

void Gui::PopTextFont() const
{
	ImGui::PopFont();
}

void Gui::PopTextInputStyles() const
{
	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(5);
	PopTextFont();
}

void Gui::PushItemSpacing(const Vector2& itemSpacing) const
{
	// NOTE: Nothing is pushed when both axes are UNSET
	const bool hasItemSpacing = itemSpacing.x != UNSET || itemSpacing.y != UNSET;
	if (!hasItemSpacing)
	{
		return;
	}

	// NOTE: An UNSET axis keeps the parent's spacing
	const ImVec2 parentItemSpacing = ImGui::GetStyle().ItemSpacing;
	const float itemSpacingX = itemSpacing.x != UNSET ? itemSpacing.x : parentItemSpacing.x;
	const float itemSpacingY = itemSpacing.y != UNSET ? itemSpacing.y : parentItemSpacing.y;

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(itemSpacingX, itemSpacingY));
}

void Gui::PushScrollbarStyles(const Scrollbar& scrollbar) const
{
	// NOTE: Nothing drawn when DISABLED and both are needed or ImGui's style colors stay
	if (scrollbar.mode == Scrollbar::Mode::DISABLED)
	{
		return;
	}

	if (scrollbar.width != UNSET)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, scrollbar.width);
	}

	// NOTE: Both colors are needed or ImGui's style colors stay
	const bool hasColors = !scrollbar.color.IsEmpty() && !scrollbar.colorHovered.IsEmpty();
	if (hasColors)
	{
		// NOTE: Transparent track so only the grab shows over the element's background
		ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ToImVec4(Rgba::TRANSPARENT.ToVector4()));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ToImVec4(scrollbar.color.ToVector4()));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ToImVec4(scrollbar.colorHovered.ToVector4()));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, ToImVec4(scrollbar.colorHovered.ToVector4()));
	}
}

void Gui::PushTextFont(const Font& font) const
{
	/**
	 * NOTES:
	 * 	- nullptr keeps the current font (regular font loaded first in Init())
	 * 	- 0.0f keeps the current size
	 * 	- Pushing both unchanged is valid so the push is unconditional and the caller always pops
	 * 	- ImGui 1.92+ caches each font and size once
	 */
	ImFont* imGuiFont = font.weight == Font::Weight::BOLD ? m_boldFont : nullptr;
	const float imGuiFontSize = font.size != UNSET ? font.size : 0.0f;
	ImGui::PushFont(imGuiFont, imGuiFontSize);
}

void Gui::PushTextInputStyles(const TextInput& textInput) const
{
	IM_ASSERT(!textInput.bgColor.IsEmpty() && "TextInput bgColor is not set");
	IM_ASSERT(!textInput.textColor.IsEmpty() && "TextInput textColor is not set");
	IM_ASSERT((textInput.border.height == 0.0f || !textInput.border.color.IsEmpty()) && "TextInput border color is not set");
	IM_ASSERT((textInput.placeholder.text.empty() || !textInput.placeholder.color.IsEmpty()) && "TextInput placeholder color is not set");

	// NOTE: The input and its placeholder use the same font
	PushTextFont(textInput.font);
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, textInput.border.height);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ToImVec2(textInput.padding));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, textInput.cornerRounding);
	ImGui::PushStyleColor(ImGuiCol_FrameBg, ToImVec4(textInput.bgColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(textInput.textColor.ToVector4()));
	// NOTE: ImGui draws the caret with its own color (Without it the caret stays white and disappears on a light input)
	ImGui::PushStyleColor(ImGuiCol_InputTextCursor, ToImVec4(textInput.textColor.ToVector4()));
	ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(textInput.border.color.ToVector4()));
	// NOTE: ImGui draws the placeholder with the disabled text color
	ImGui::PushStyleColor(ImGuiCol_TextDisabled, ToImVec4(textInput.placeholder.color.ToVector4()));
}

int Gui::ResizeTextInputValue(ImGuiInputTextCallbackData* callbackData)
{
	if (callbackData->EventFlag != ImGuiInputTextFlags_CallbackResize)
	{
		return 0;
	}

	std::string* value = static_cast<std::string*>(callbackData->UserData);
	value->resize(callbackData->BufTextLen);
	callbackData->Buf = value->data();

	return 0;
}

ImGuiKey Gui::ToImGuiKey(Key key) const
{
	switch (key)
	{
		case Key::D:
			return ImGuiKey_D;

		default:
			return ImGuiKey_None;
	}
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

ImGuiWindowFlags Gui::ToImGuiWindowFlags(Scrollbar::Mode scrollbarMode) const
{
	switch (scrollbarMode)
	{
		case Scrollbar::Mode::AUTO:
			return ImGuiWindowFlags_None;

		case Scrollbar::Mode::DISABLED:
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
