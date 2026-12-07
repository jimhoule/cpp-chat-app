#include "layer/ChatLayer.h"

#include "auth/AuthApi.h"
#include "conversations/ConversationsApi.h"
#include "log/Logger.h"
#include "navigation/Navigation.h"
#include "messages/MessagesApi.h"
#include "presences/PresencesApi.h"
#include "users/UsersApi.h"

#include <algorithm>

// **********
// * PUBLIC *
// **********

ChatLayer::ChatLayer(
    const std::string& id,
    const Gui& gui,
    Navigation& navigation,
    AuthApi& authApi,
    ConversationsApi& conversationsApi,
    MessagesApi& messagesApi,
    PresencesApi& presencesApi,
    UsersApi& usersApi,
    Logger& logger
)
    : Layer(id, logger)
    , m_gui(gui)
    , m_navigation(navigation)
    , m_authApi(authApi)
    , m_conversationsApi(conversationsApi)
    , m_messagesApi(messagesApi)
    , m_presencesApi(presencesApi)
    , m_usersApi(usersApi)
    , m_loggedOutObserver(*this, &ChatLayer::HandleLoggedOut)
    , m_allOpenConversationsFoundObserver(*this, &ChatLayer::HandleAllOpenConversationsFound)
    , m_allOpenMessagesReadStatesFoundObserver(*this, &ChatLayer::HandleAllOpenMessagesReadStatesFound)
    , m_conversationClosedObserver(*this, &ChatLayer::HandleConversationClosed)
    , m_conversationOpenedObserver(*this, &ChatLayer::HandleConversationOpened)
    , m_conversationReopenedObserver(*this, &ChatLayer::HandleConversationReopened)
    , m_messageCreatedObserver(*this, &ChatLayer::HandleMessageCreated)
    , m_messagesMarkedReadObserver(*this, &ChatLayer::HandleMessagesMarkedRead)
    , m_messagesPageFoundObserver(*this, &ChatLayer::HandleMessagesPageFound)
    , m_messagesReadStateFoundObserver(*this, &ChatLayer::HandleMessagesReadStateFound)
    , m_allPresencesFoundObserver(*this, &ChatLayer::HandleAllPresencesFound)
    , m_allOpenPresencesFoundObserver(*this, &ChatLayer::HandleAllOpenPresencesFound)
    , m_userOfflineObserver(*this, &ChatLayer::HandleUserOffline)
    , m_userOnlineObserver(*this, &ChatLayer::HandleUserOnline)
    , m_usersSearchedObserver(*this, &ChatLayer::HandleUsersSearched)
{}

void ChatLayer::OnAttach()
{
    m_authApi.GetLoggedOutSubject().Subscribe(&m_loggedOutObserver);
    m_conversationsApi.GetAllOpenConversationsFoundSubject().Subscribe(&m_allOpenConversationsFoundObserver);
    m_conversationsApi.GetConversationClosedSubject().Subscribe(&m_conversationClosedObserver);
    m_conversationsApi.GetConversationOpenedSubject().Subscribe(&m_conversationOpenedObserver);
    m_conversationsApi.GetConversationReopenedSubject().Subscribe(&m_conversationReopenedObserver);
    m_messagesApi.GetAllOpenMessagesReadStatesFoundSubject().Subscribe(&m_allOpenMessagesReadStatesFoundObserver);
    m_messagesApi.GetMessageCreatedSubject().Subscribe(&m_messageCreatedObserver);
    m_messagesApi.GetMessagesMarkedReadSubject().Subscribe(&m_messagesMarkedReadObserver);
    m_messagesApi.GetMessagesPageFoundSubject().Subscribe(&m_messagesPageFoundObserver);
    m_messagesApi.GetMessagesReadStateFoundSubject().Subscribe(&m_messagesReadStateFoundObserver);
    m_presencesApi.GetAllPresencesFoundSubject().Subscribe(&m_allPresencesFoundObserver);
    m_presencesApi.GetAllOpenPresencesFoundSubject().Subscribe(&m_allOpenPresencesFoundObserver);
    m_presencesApi.GetUserOfflineSubject().Subscribe(&m_userOfflineObserver);
    m_presencesApi.GetUserOnlineSubject().Subscribe(&m_userOnlineObserver);
    m_usersApi.GetUsersSearchedSubject().Subscribe(&m_usersSearchedObserver);

    m_conversationsApi.FindAllOpen();

    // Textures
    const Texture::LoadResult blankImageTextureLoadResult = m_blankImageTexture.Load("../../assets/Blank.jpg", 0);
    if (blankImageTextureLoadResult != Texture::LoadResult::OK)
    {
        m_logger.Error("Could not load texture Blank.jpg, " + m_blankImageTexture.ConvertLoadResultToString(blankImageTextureLoadResult));
    }
    m_blankImageTexture.Bind();

    const Texture::LoadResult closableImageTextureLoadResult = m_closableImageTexture.Load("../../assets/Closable.png", 1);
    if (closableImageTextureLoadResult != Texture::LoadResult::OK)
    {
        m_logger.Error("Could not load texture Closable.png, " + m_closableImageTexture.ConvertLoadResultToString(closableImageTextureLoadResult));
    }
    m_closableImageTexture.Bind();

    const Texture::LoadResult whiteLeftArrowImageTextureLoadResult = m_whiteLeftArrowImageTexture.Load("../../assets/WhiteLeftArrow.png", 2);
    if (whiteLeftArrowImageTextureLoadResult != Texture::LoadResult::OK)
    {
        m_logger.Error("Could not load texture WhiteLeftArrow.png, " + m_whiteLeftArrowImageTexture.ConvertLoadResultToString(whiteLeftArrowImageTextureLoadResult));
    }
    m_whiteLeftArrowImageTexture.Bind();
}

void ChatLayer::OnDetach()
{
    m_authApi.GetLoggedOutSubject().Unsubscribe(&m_loggedOutObserver);
    m_conversationsApi.GetAllOpenConversationsFoundSubject().Unsubscribe(&m_allOpenConversationsFoundObserver);
    m_conversationsApi.GetConversationClosedSubject().Unsubscribe(&m_conversationClosedObserver);
    m_conversationsApi.GetConversationOpenedSubject().Unsubscribe(&m_conversationOpenedObserver);
    m_conversationsApi.GetConversationReopenedSubject().Unsubscribe(&m_conversationReopenedObserver);
    m_messagesApi.GetAllOpenMessagesReadStatesFoundSubject().Unsubscribe(&m_allOpenMessagesReadStatesFoundObserver);
    m_messagesApi.GetMessageCreatedSubject().Unsubscribe(&m_messageCreatedObserver);
    m_messagesApi.GetMessagesMarkedReadSubject().Unsubscribe(&m_messagesMarkedReadObserver);
    m_messagesApi.GetMessagesPageFoundSubject().Unsubscribe(&m_messagesPageFoundObserver);
    m_messagesApi.GetMessagesReadStateFoundSubject().Unsubscribe(&m_messagesReadStateFoundObserver);
    m_presencesApi.GetAllPresencesFoundSubject().Unsubscribe(&m_allPresencesFoundObserver);
    m_presencesApi.GetAllOpenPresencesFoundSubject().Unsubscribe(&m_allOpenPresencesFoundObserver);
    m_presencesApi.GetUserOfflineSubject().Unsubscribe(&m_userOfflineObserver);
    m_presencesApi.GetUserOnlineSubject().Unsubscribe(&m_userOnlineObserver);
    m_usersApi.GetUsersSearchedSubject().Unsubscribe(&m_usersSearchedObserver);
    
    Reset();
}

void ChatLayer::OnRender()
{
    // WINDOW
    Gui::Window chatWindow = {};
    chatWindow.name = "chatWindow";
    chatWindow.size = m_gui.GetViewportSize();
    chatWindow.bgColor = Rgba(26, 30, 67, 255);
    chatWindow.DrawContent = [this]() {
        const Vector2 mainWindowAvailableSpace = m_gui.GetAvailableSpace();

        // NAVBAR CONTAINER
        Gui::Container navbarContainer = {};
        navbarContainer.id = "navbarContainer";
        navbarContainer.size = Vector2(mainWindowAvailableSpace.x, mainWindowAvailableSpace.y * 0.15f);
        navbarContainer.padding = Vector2(15.0f, 15.0f);
        // NOTE: Transparent background
        navbarContainer.bgColor = Rgba(0, 0, 0, 0);
        navbarContainer.DrawContent = [this](const Gui::ContainerState& state) {
            const Vector2 navbarContainerAvailableSpace = m_gui.GetAvailableSpace();

            // NAVBAR
            Gui::Container navbar = {};
            navbar.id = "navbar";
            navbar.size = Vector2(navbarContainerAvailableSpace);
            navbar.cornerRounding = 10.f;
            navbar.bgColor = Rgba(50, 56, 102, 255);
            navbar.DrawContent = [this](const Gui::ContainerState& state) {
                const Vector2 navbarAvailableSpace = m_gui.GetAvailableSpace();

                // SEARCH TEXT INPUT CONTAINER
                Gui::Container searchTextInputContainer = {};
                searchTextInputContainer.id = "searchTextInputContainer";
                searchTextInputContainer.size = Vector2(navbarAvailableSpace.x * 0.50f, navbarAvailableSpace.y);
                searchTextInputContainer.cornerRounding = 10.0f;
                // NOTE: Transparent background
                searchTextInputContainer.bgColor = Rgba(0, 0, 0, 0);
                searchTextInputContainer.DrawContent = [this](const Gui::ContainerState& state) {
                    const Vector2 searchTextInputContainerAvailableSpace = m_gui.GetAvailableSpace();

                    // SEARCH MODAL
                    Gui::Modal searchModal = {};
                    searchModal.id = "searchModal";
                    searchModal.size = m_gui.GetViewportSize();

                    Gui::Container searchModalHeaderContainer = {};
                    searchModalHeaderContainer.id = "searchModalHeaderContainer";
                    searchModalHeaderContainer.size = Vector2(searchModal.size.x , 0.0f);
                    // NOTE: Transparent background
                    searchModalHeaderContainer.bgColor = Rgba(0, 0, 0, 0);
                    searchModalHeaderContainer.cornerRounding = searchModal.cornerRounding;
                    searchModalHeaderContainer.isAutoResizableY = true;
                    searchModalHeaderContainer.DrawContent = [this, &searchModal](const Gui::ContainerState& state) {
                        const Vector2 searchModalHeaderContainerAvailableSpace = m_gui.GetAvailableSpace();

                        Gui::Container searchModalCloseImageButtonContainer = {};
                        searchModalCloseImageButtonContainer.id = "searchModalCloseImageButtonContainer";
                        searchModalCloseImageButtonContainer.size = Vector2(
                            searchModalHeaderContainerAvailableSpace.y ,
                            searchModalHeaderContainerAvailableSpace.y
                        );
                        searchModalCloseImageButtonContainer.padding = Vector2(10.0f, 10.0f);
                        // NOTE: Transparent background
                        searchModalCloseImageButtonContainer.bgColor = Rgba(0, 0, 0, 0);
                        searchModalCloseImageButtonContainer.DrawContent = [this, &searchModal](const Gui::ContainerState& state) {
                            Gui::Image SearchModalCloseImageButtonImage = {};
                            SearchModalCloseImageButtonImage.textureId = m_whiteLeftArrowImageTexture.GetId();
                            SearchModalCloseImageButtonImage.size = m_gui.GetAvailableSpace();
                            SearchModalCloseImageButtonImage.tintColor = Rgba(255, 255, 255, 255);

                            Gui::ImageButton searchModalCloseImageButton = {};
                            searchModalCloseImageButton.id = "searchModalCloseImageButton";
                            searchModalCloseImageButton.image = SearchModalCloseImageButtonImage;
                            searchModalCloseImageButton.tintColorHovered = Rgba(200, 200, 0, 255);
                            searchModalCloseImageButton.OnClick = [this, &searchModal]() {
                                m_gui.CloseModal(searchModal.id);
                            };

                            m_gui.DrawImageButton(searchModalCloseImageButton);
                        };

                        m_gui.DrawContainer(searchModalCloseImageButtonContainer);

                        Gui::Placeholder searchModalTextInputPlaceholder = {};
                        searchModalTextInputPlaceholder.text = "Enter search here...";

                        Gui::TextInput searchModalTextInput = {};
                        searchModalTextInput.id = "searchModalTextInput";
                        searchModalTextInput.padding = Vector2(15.0f, 15.0f);
                        searchModalTextInput.cornerRounding = 10.f;
                        searchModalTextInput.bgColor = Rgba(0, 0, 0, 0);
                        searchModalTextInput.placeholder  = searchModalTextInputPlaceholder;

                        Gui::TextInputSingleline searchModalTextInputSingleline = {};
                        searchModalTextInputSingleline.textInput = searchModalTextInput;
                        searchModalTextInputSingleline.width = searchModalHeaderContainerAvailableSpace.x - searchModalHeaderContainerAvailableSpace.y;

                        m_gui.DisplayInline();
                        m_gui.SetPositionX(searchModalCloseImageButtonContainer.size.x);
                        m_gui.DrawTextInputSingleline(m_searchUsersValue, searchModalTextInputSingleline);

                        Gui::Divider bottomDivider = {};
                        bottomDivider.color = Rgba(100, 100, 100, 255);

                        m_gui.SetPositionY(searchModalHeaderContainerAvailableSpace.y - bottomDivider.height);
                        m_gui.DrawDivider(bottomDivider);

                    };

                    Gui::Container searchModalBodyContainer = {};
                    searchModalBodyContainer.id = "searchModalBodyContainer";
                    searchModalBodyContainer.size = Vector2(searchModal.size.x , 0.0f);
                    searchModalBodyContainer.padding = Vector2(15.0f, 15.0f);
                    // NOTE: Transparent background
                    searchModalBodyContainer.bgColor = Rgba(0, 0, 0, 0);
                    searchModalBodyContainer.cornerRounding = searchModal.cornerRounding;
                    searchModalBodyContainer.isAutoResizableY = true;
                    searchModalBodyContainer.DrawContent = [this, &searchModal](const Gui::ContainerState& state) {
                        if (m_searchUsersValue.empty())
                        {
                            return;
                        }

                        const Vector2 searchModalBodyContainerAvailableSpace = m_gui.GetAvailableSpace();

                        for (std::size_t index = 0; index < m_searchedUsers.size(); index++)
                        {
                            // NOTE: Nothing erases during the loop so using a const reference is fine here
                            const UserView& user = m_searchedUsers[index];

                            // USER CONTAINER
                            Gui::Container userContainer = {};
                            userContainer.id = user.id;
                            userContainer.size = Vector2(searchModalBodyContainerAvailableSpace.x, 40.0f);
                            userContainer.cornerRounding = 10.f;
                            // NOTE: Transparent background
                            userContainer.bgColor = Rgba(0, 0, 0, 0);
                            userContainer.bgColorHovered = Rgba(50, 56, 102, 255);
                            userContainer.isAutoResizableY = true;
                            userContainer.OnClick = [this, &searchModal, &user]() {
                                HandleSearchedUserButtonClicked(user.id);
                                
                                m_gui.CloseModal(searchModal.id);
                                m_searchUsersValue = "";
                            };
                            userContainer.DrawContent = [this, &user](const Gui::ContainerState& state) {
                                const Vector2 userContainerAvailableSpace = m_gui.GetAvailableSpace();

                                // USER IMAGE
                                Gui::Image userImage = {};
                                userImage.textureId = m_blankImageTexture.GetId();
                                userImage.size = Vector2(userContainerAvailableSpace.y, userContainerAvailableSpace.y);
                                userImage.cornerRounding = 10.0f;

                                m_gui.DrawImage(userImage);

                                // USER TEXT
                                Gui::Text userText = {};
                                userText.value = user.firstName + " " + user.lastName;

                                m_gui.DisplayInline();
                                m_gui.SetPositionX(userImage.size.x * 1.3f);
                                Vector2 textSize = m_gui.GetTextSize(userText.value);
                                m_gui.AlignCenterY(textSize.y);
                                m_gui.DrawText(userText);
                            };

                            m_gui.DrawContainer(userContainer);
                        }
                    };

                    searchModal.headerContainer = searchModalHeaderContainer;
                    searchModal.bodyContainer = searchModalBodyContainer;

                    m_gui.DrawModal(searchModal);

                    // SEARCH TEXT INPUT
                    Gui::Placeholder searchTextInputPlaceholder = {};
                    searchTextInputPlaceholder.color = Rgba(120, 125, 172, 255);
                    if (!m_gui.AreAnyModalsOpen())
                    {
                        searchTextInputPlaceholder.text = "Enter search here...";
                    }

                    Gui::TextInput searchTextInput = {};
                    searchTextInput.id = "searchTextInput";
                    searchTextInput.padding = Vector2(15.0f, 15.0f);
                    searchTextInput.cornerRounding = 10.f;
                    searchTextInput.bgColor = Rgba(26, 30, 67, 255);
                    searchTextInput.placeholder = searchTextInputPlaceholder;
                    searchTextInput.OnClick = [this, &searchModal]() {
                        m_gui.OpenModal(searchModal.id);
                    };

                    Gui::TextInputSingleline searchTextInputSingleline = {};
                    searchTextInputSingleline.textInput = searchTextInput;
                    searchTextInputSingleline.width = searchTextInputContainerAvailableSpace.x * 0.80f;

                    // NOTE: searchTextInputSingleline is only a trigger to show searchModal
                    std::string emptyValue = "";
                    float searchTextInputSinglelineHeight = m_gui.GetTextInputSinglelineHeight();
                    m_gui.AlignCenter(Vector2(searchTextInputSingleline.width, searchTextInputSinglelineHeight));
                    m_gui.DrawTextInputSingleline(emptyValue, searchTextInputSingleline);
                };

                m_gui.DrawContainer(searchTextInputContainer);

                // SETTINGS CONTAINER
                Gui::Container settingsContainer = {};
                settingsContainer.id = "settingsContainer";
                settingsContainer.size = Vector2(navbarAvailableSpace.x * 0.50f, navbarAvailableSpace.y);
                settingsContainer.cornerRounding = 10.0f;
                // NOTE: Transparent background
                settingsContainer.bgColor = Rgba(0, 0, 0, 0);
                settingsContainer.DrawContent = [this](const Gui::ContainerState& state) {
                    const Vector2 settingsContainerAvailableSpace = m_gui.GetAvailableSpace();

                    // CURRENT USER IMAGE CONTAINER
                    Gui::Container currentUserImageContainer = {};
                    currentUserImageContainer.id = "currentUserImageContainer";
                    currentUserImageContainer.size = Vector2(settingsContainerAvailableSpace.y, settingsContainerAvailableSpace.y);
                    currentUserImageContainer.cornerRounding = 10.f;
                    currentUserImageContainer.padding = Vector2(10.0f, 10.0f);
                    // NOTE: Transparent background
                    currentUserImageContainer.bgColor = Rgba(0, 0, 0, 0);
                    currentUserImageContainer.DrawContent = [this](const Gui::ContainerState& state) {
                        // CURRENT USER IMAGE BUTTON
                        Gui::Image currentUserImage = {};
                        currentUserImage.textureId = m_blankImageTexture.GetId();
                        currentUserImage.size = m_gui.GetAvailableSpace();
                        currentUserImage.tintColor = Rgba(255, 255, 255, 255);
                        currentUserImage.cornerRounding = 10.0f;

                        Gui::ImageButton currentUserImageButton = {};
                        currentUserImageButton.id = "currentUserImageButton";
                        currentUserImageButton.image = currentUserImage;
                        currentUserImageButton.tintColorHovered = Rgba(200, 200, 0, 255);
                        currentUserImageButton.OnClick = [this]() {
                            m_isSettingsDropDownMenuOpen = !m_isSettingsDropDownMenuOpen;
                        };

                        // NOTE: Read before drwaing the image because the presence dot needs its top left corner
                        const Vector2 currentUserImageButtonPosition = m_gui.GetPosition();

                        m_gui.DrawImageButton(currentUserImageButton);

                        // CURRENT USER PRESENCE DOT
                        DrawPresenceDot(m_authApi.GetCurrentUser()->id, currentUserImageButtonPosition, currentUserImage.size);

                        // Closes setting drop down menu if a modal is open
                        if (m_gui.AreAnyModalsOpen())
                        {
                            m_isSettingsDropDownMenuOpen = false;
                        }

                        if (!m_isSettingsDropDownMenuOpen)
                        {
                            return;
                        }

                        // SETTINGS DROP DOWN MENU
                        Gui::DropDownMenuItem profileDropDownMenuItem = {};
                        profileDropDownMenuItem.text = "Profile";
                        profileDropDownMenuItem.textColor = Rgba(255, 255, 255, 255);
                        profileDropDownMenuItem.bgColorHovered = Rgba(50, 56, 102, 255);
                        profileDropDownMenuItem.OnClick = [this]() {
                            m_logger.Info("Profile clicked!");
                        };

                        Gui::DropDownMenuItem preferencesDropDownMenuItem = {};
                        preferencesDropDownMenuItem.text = "Preferences";
                        preferencesDropDownMenuItem.textColor = Rgba(255, 255, 255, 255);
                        preferencesDropDownMenuItem.bgColorHovered = Rgba(50, 56, 102, 255);
                        preferencesDropDownMenuItem.OnClick = [this]() {
                            m_logger.Info("Preferences clicked!");
                        };

                        Gui::DropDownMenuItem logoutDropDownMenuItem = {};
                        logoutDropDownMenuItem.text = "Logout";
                        logoutDropDownMenuItem.textColor = Rgba(255, 255, 255, 255);
                        logoutDropDownMenuItem.bgColorHovered = Rgba(50, 56, 102, 255);
                        logoutDropDownMenuItem.OnClick = [this]() {
                            HandleLogoutButtonClicked();
                        };

                        std::vector<std::shared_ptr<Gui::DropDownMenuItem>> dropDownMenuItems = {
                            std::make_shared<Gui::DropDownMenuItem>(profileDropDownMenuItem),
                            std::make_shared<Gui::DropDownMenuItem>(preferencesDropDownMenuItem),
                            std::make_shared<Gui::DropDownMenuItem>(logoutDropDownMenuItem),
                        };

                        // Calculates drop down menu size
                        Vector2 dropDownMenuSize = Vector2(0.0f, 0.0f);
                        for (std::shared_ptr<Gui::DropDownMenuItem> dropDownMenuItem : dropDownMenuItems)
                        {
                            Vector2 textSize = m_gui.GetTextSize(dropDownMenuItem->text);

                            dropDownMenuSize.y += textSize.y;
                            dropDownMenuSize.x = std::max(dropDownMenuSize.x, textSize.x);
                        }

                        Gui::Border settingsDropDownMenuBorder = {};
                        settingsDropDownMenuBorder.color = Rgba(255, 255, 255, 255);
                        settingsDropDownMenuBorder.height = 2.0f;

                        Gui::DropDownMenu settingsDropDownMenu = {};
                        settingsDropDownMenu.border = settingsDropDownMenuBorder;
                        settingsDropDownMenu.size = dropDownMenuSize;
                        settingsDropDownMenu.originOffset = Vector2(-80.0f, 10.0f);
                        settingsDropDownMenu.outerPadding = Vector2(15.0f, 15.0f);
                        settingsDropDownMenu.bgColor = Rgba(26, 30, 67, 255);
                        settingsDropDownMenu.cornerRounding = 10.0f;
                        settingsDropDownMenu.lineHeight = 10.0f;
                        settingsDropDownMenu.items = dropDownMenuItems;

                        m_gui.DrawDropDownMenu(settingsDropDownMenu);

                    };

                    m_gui.SetPositionX(settingsContainerAvailableSpace.x - currentUserImageContainer.size.x);
                    m_gui.DrawContainer(currentUserImageContainer);
                };

                m_gui.DisplayInline();
                m_gui.SetPositionX(searchTextInputContainer.size.x);
                m_gui.DrawContainer(settingsContainer);
            };

            m_gui.DrawContainer(navbar);
        };

        m_gui.DrawContainer(navbarContainer);

        // CHATS CONTAINER
        Gui::Container chatsContainer = {};
        chatsContainer.id = "chatsContainer";
        chatsContainer.size = Vector2(mainWindowAvailableSpace.x * 0.25f, mainWindowAvailableSpace.y - navbarContainer.size.y);
        chatsContainer.padding = Vector2(15.0f, 15.0f);
        // NOTE: Transparent background
        chatsContainer.bgColor = Rgba(0, 0, 0, 0);
        chatsContainer.DrawContent = [this](const Gui::ContainerState& state) {
            const Vector2 chatsContainerAvailableSpace = m_gui.GetAvailableSpace();

            // CONVERSATIONS CONTAINER
            Gui::Container conversationsContainer = {};
            conversationsContainer.id = "conversationsContainer";
            conversationsContainer.size = Vector2(chatsContainerAvailableSpace);
            conversationsContainer.cornerRounding = 10.f;
            conversationsContainer.bgColor = Rgba(50, 56, 102, 255);
            conversationsContainer.DrawContent = [this](const Gui::ContainerState& state) {
                const Vector2 conversationsContainerAvailableSpace = m_gui.GetAvailableSpace();

                // CONVERSATIONS NODE
                Gui::Node conversationsNode = {};
                conversationsNode.name = "Conversations";
                conversationsNode.DrawContent = [this]() {
                    const Vector2 conversationsNodeAvailableSpace = m_gui.GetAvailableSpace();

                    for (std::size_t index = 0; index < m_conversations.size(); index++)
                    {
                        const ConversationView conversation = m_conversations[index];

                        // CONVERSATION CONTAINER
                        Rgba bgColor = Rgba(50, 56, 102, 255);
                        if (conversation.id == m_selectedConversationId) bgColor = Rgba(100, 100, 100, 255);

                        Gui::Container conversationContainer = {};
                        conversationContainer.id = "conversationContainer" + conversation.id;
                        conversationContainer.size = Vector2(conversationsNodeAvailableSpace.x, conversationsNodeAvailableSpace.y * 0.05f);
                        conversationContainer.cornerRounding = 10.f;
                        conversationContainer.bgColor = bgColor;
                        conversationContainer.bgColorHovered = Rgba(0, 0, 0, 255);
                        conversationContainer.isAutoResizableY = true;
                        conversationContainer.OnClick = [this, &conversation]() {
                            SelectConversation(conversation.id);
                        };
                        conversationContainer.DrawContent = [this, &conversation, index](const Gui::ContainerState& state) {
                            const Vector2 conversationContainerAvailableSpace = m_gui.GetAvailableSpace();
                            
                            const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(conversation.id);
                            const bool hasUnreadMessages = messagesReadState != nullptr && messagesReadState->unreadCount > 0;

                            // CONVERSATION IMAGE
                            Gui::Image conversationImage = {};
                            conversationImage.textureId = m_blankImageTexture.GetId();
                            conversationImage.size = Vector2(conversationContainerAvailableSpace.y, conversationContainerAvailableSpace.y);
                            conversationImage.cornerRounding = 10.0f;

                            // NOTE: Read before drwaing the image because the presence dot needs its top left corner
                            const Vector2 conversationImageButtonPosition = m_gui.GetPosition();

                            m_gui.DrawImage(conversationImage);

                            // CONVERSATION TEXT
                            Gui::Text conversationText = {};
                            conversationText.color = Rgba(255, 255, 255, 180);

                            // Changes styles when there are unread messages
                            if (hasUnreadMessages)
                            {
                                conversationText.color = Rgba(255, 255, 255, 255);
                                conversationText.weight = Gui::FontWeight::BOLD;
                            }

                            /**
                             * NOTES:
                             *  - Selects first user that is not the current user
                             *  - Starts with the current user so a conversation with oneself fallsback to it
                             */
                            const UserView* displayedConversationUser = m_authApi.GetCurrentUser();
                            for (const ConversationUserView& conversationUser : conversation.users)
                            {
                                if (conversationUser.user.id != displayedConversationUser->id)
                                {
                                    displayedConversationUser = &conversationUser.user;
                                    break;
                                }
                            }

                            conversationText.value = displayedConversationUser->firstName;

                            const bool isSelfConversation = displayedConversationUser == m_authApi.GetCurrentUser();
                            if (isSelfConversation)
                            {
                                conversationText.value += " (you)";
                            }

                            if (conversation.users.size() <= 2)
                            {
                                // CONVERSATION PRESENCE DOT
                                DrawPresenceDot(displayedConversationUser->id, conversationImageButtonPosition, conversationImage.size);
                            }

                            m_gui.SetPositionX(conversationImage.size.x + 10.0f);
                            m_gui.DrawText(conversationText);

                            if (state.isHovered)
                            {
                                // CLOSE CONVERSATION IMAGE BUTTON CONTAINER
                                Gui::Container closeConversationImageButtonContainer = {};
                                closeConversationImageButtonContainer.id = "closeConversationImageButtonContainer" + conversation.id;
                                closeConversationImageButtonContainer.size = conversationImage.size;
                                closeConversationImageButtonContainer.padding = Vector2(5.0f, 5.0f);
                                // NOTE: Transparent background
                                closeConversationImageButtonContainer.bgColor = Rgba(0, 0, 0, 0);
                                closeConversationImageButtonContainer.DrawContent = [this, &conversation, index](const Gui::ContainerState& state) {
                                    // CLOSE CONVERSATION IMAGE BUTTON
                                    Gui::Image closeConversationImageButtonImage = {};
                                    closeConversationImageButtonImage.textureId = m_closableImageTexture.GetId();
                                    closeConversationImageButtonImage.size = m_gui.GetAvailableSpace();
                                    closeConversationImageButtonImage.tintColor = Rgba(255, 255, 255, 255);
                                    closeConversationImageButtonImage.cornerRounding = 0.0f;

                                    Gui::ImageButton closeConversationImageButton = {};
                                    closeConversationImageButton.id = "closeConversationImageButton" + conversation.id;
                                    closeConversationImageButton.image = closeConversationImageButtonImage;
                                    closeConversationImageButton.tintColorHovered = Rgba(200, 200, 0, 255);
                                    closeConversationImageButton.OnClick = [this, index]() {
                                        const std::string id = m_conversations[index].id;
                                        HandleCloseConversationButtonClicked(id);
                                    };

                                    m_gui.DrawImageButton(closeConversationImageButton);
                                };

                                m_gui.DisplayInline();
                                m_gui.SetPositionX(conversationContainerAvailableSpace.x - closeConversationImageButtonContainer.size.x);
                                m_gui.DrawContainer(closeConversationImageButtonContainer);

                                return;
                            }

                            if (!hasUnreadMessages)
                            {
                                return;
                            }

                            // CONVERSATION UNREAD MESSAGES BADGE
                            Gui::Container conversationUnreadMessagesBadge = {};
                            conversationUnreadMessagesBadge.id = "conversationUnreadMessagesBadge" + conversation.id;
                            conversationUnreadMessagesBadge.size = Vector2(std::floor(conversationContainerAvailableSpace.y * 0.75f), std::floor(conversationContainerAvailableSpace.y * 0.75f));
                            conversationUnreadMessagesBadge.bgColor = Rgba(255, 0, 0, 255);
                            conversationUnreadMessagesBadge.cornerRounding = conversationUnreadMessagesBadge.size.y * 0.5f;
                            conversationUnreadMessagesBadge.DrawContent = [this, messagesReadState](const Gui::ContainerState& state) {
                                const Vector2 conversationUnreadMessagesBadgeAvailableSpace = m_gui.GetAvailableSpace();

                                // CONVERSATION UNREAD MESSAGES BADGE TEXT
                                Gui::Text conversationUnreadMessagesBadgeText = {};
                                conversationUnreadMessagesBadgeText.color = Rgba(255, 255, 255, 255);
                                conversationUnreadMessagesBadgeText.height = conversationUnreadMessagesBadgeAvailableSpace.y * 0.75f;
                                conversationUnreadMessagesBadgeText.value = std::to_string(messagesReadState->unreadCount);
                                conversationUnreadMessagesBadgeText.weight = Gui::FontWeight::BOLD;

                                const Vector2 conversationUnreadMessagesBadgeTextSize = m_gui.GetTextSize(conversationUnreadMessagesBadgeText);
                                
                                m_gui.AlignCenter(conversationUnreadMessagesBadgeTextSize);
                                /**
                                 * NOTES:
                                 *  - ImGui rounds the font's ascent up (ImCeil in imgui_draw.cpp) so text sits up to 1px low
                                 *  - Lifted to look centered
                                 */
                                m_gui.SetPositionY(m_gui.GetPositionY() - 1.0f);
                                m_gui.DrawText(conversationUnreadMessagesBadgeText);
                            };

                            m_gui.DisplayInline();
                            m_gui.AlignCenterY(conversationUnreadMessagesBadge.size.y);
                            // NOTE: Leaves half a badge of margin on the right
                            m_gui.SetPositionX(conversationContainerAvailableSpace.x - (conversationUnreadMessagesBadge.size.x * 1.5f));
                            m_gui.DrawContainer(conversationUnreadMessagesBadge);
                        };

                        m_gui.DrawContainer(conversationContainer);
                    }
                };

                m_gui.DrawNode(conversationsNode);
            };

            m_gui.DrawContainer(conversationsContainer);
        };

        m_gui.DrawContainer(chatsContainer);

        // SELECTED CONVERSATION CONTAINER
        Gui::Container selectedConversationContainer = {};
        selectedConversationContainer.id = "selectedConversationContainer";
        selectedConversationContainer.size = Vector2(mainWindowAvailableSpace.x * 0.75f, mainWindowAvailableSpace.y * 0.70f);
        selectedConversationContainer.padding = Vector2(15.0f, 15.0f);
        // NOTE: Transparent background
        selectedConversationContainer.bgColor = Rgba(0, 0, 0, 0);
        selectedConversationContainer.DrawContent = [this](const Gui::ContainerState& state) {
            const Vector2 selectedConversationContainerAvailableSpace = m_gui.GetAvailableSpace();

            // MESSSAGES CONTAINER
            Gui::Container messagesContainer = {};
            // NOTE: One id per conversation so ImGui keeps each conversation's scroll position
            messagesContainer.id = "messagesContainer" + m_selectedConversationId;
            messagesContainer.size = Vector2(selectedConversationContainerAvailableSpace);
            messagesContainer.cornerRounding = 10.f;
            messagesContainer.bgColor = Rgba(50, 56, 102, 255);
            // NOTE: Correction measured on the previous frame (Gui::UNSET when none)
            messagesContainer.scrollY = m_messagesScrollAnchor.ConsumeCorrectedScrollY();
            messagesContainer.DrawContent = [this](const Gui::ContainerState& state) {
                const Vector2 messagesContainerAvailableSpace = m_gui.GetAvailableSpace();

                // NOTE: Not drawing messages if no conversation is selected
                const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(m_selectedConversationId);
                if (messageHistory == nullptr)
                {
                    return;
                }

                /**
                 * NOTES:
                 *  - Cursor Y before the first message is drawn (starts below the container padding, not at 0)
                 *  - The cursor moves down as each message is drawn so GetPositionY() - messagesTopY is how far
                 *    a message is from the top of the list
                 *  - Before the merge the anchor was the first message (offset 0) and its offset after the merge is
                 *    how far the new page pushed it down which is how much the scroll must move to keep it in place
                 */
                const float messagesTopY = m_gui.GetPositionY();
                const std::string& currentUserId = m_authApi.GetCurrentUser()->id;
                for (const MessageView& message : messageHistory->messages)
                {
                    const bool isFirstUnread = m_messagesFirstUnreadMatcher.Match(message, currentUserId);
                    if (isFirstUnread)
                    {
                        // MESSAGE UNREAD DIVIDER CONTAINER
                        Gui::Container messageUnreadDividerContainer = {};
                        messageUnreadDividerContainer.id = "messageUnreadDividerContainer";
                        messageUnreadDividerContainer.size = Vector2(messagesContainerAvailableSpace.x, 0.0f);
                        // NOTE: Transparent background
                        messageUnreadDividerContainer.bgColor = Rgba(0, 0, 0, 0);
                        messageUnreadDividerContainer.isAutoResizableY = true;
                        messageUnreadDividerContainer.DrawContent = [this](const Gui::ContainerState& state) {
                            const Vector2 messageUnreadDividerContainerAvailableSpace = m_gui.GetAvailableSpace();
                            const float messageUnreadDividerContainerTopY = m_gui.GetPositionY();

                            // MESSAGE UNREAD DIVIDER TEXT
                            Gui::Text messageUnreadDividerText = {};
                            // NOTE: Leading spaces is the gap between the line and the text
                            messageUnreadDividerText.value = "   New";
                            messageUnreadDividerText.color = Rgba(255, 0, 0, 255);
                            messageUnreadDividerText.weight = Gui::FontWeight::BOLD;

                            const Vector2 messageUnreadDividerTextSize = m_gui.GetTextSize(messageUnreadDividerText);
                            m_gui.SetPosition(Vector2(messageUnreadDividerContainerAvailableSpace.x - messageUnreadDividerTextSize.x, messageUnreadDividerContainerTopY));
                            m_gui.DrawText(messageUnreadDividerText);

                            // MESSAGE UNREAD DIVIDER
                            Gui::Divider messageUnreadDivider = {};
                            messageUnreadDivider.color = Rgba(255, 0, 0, 255);
                            messageUnreadDivider.height = 3.0f;
                            messageUnreadDivider.width = messageUnreadDividerContainerAvailableSpace.x - messageUnreadDividerTextSize.x;

                            /**
                             * NOTES:
                             *  - Line is vertically centered on the text
                             *  - Not using AlignCenterY() because an auto resized container has no height on its first frame
                             */
                            m_gui.SetPositionY(messageUnreadDividerContainerTopY + messageUnreadDividerTextSize.y * 0.5f);
                            m_gui.DrawDivider(messageUnreadDivider);
                        };

                        m_gui.DrawContainer(messageUnreadDividerContainer);
                    }

                    const float messageOffsetY = m_gui.GetPositionY() - messagesTopY;
                    // NOTE: A message's Y is only known right before it is drawn so each one is passed and ScrollAnchor keeps the anchor's Y
                    m_messagesScrollAnchor.MeasureItem(message.id, messageOffsetY, m_gui.GetScrollPositionY());

                    // MESSAGE CONTAINER
                    // NOTE: Using message id (not index) so prepending a page does not hand each message another message's ImGui state
                    Gui::Container messageContainer = {};
                    messageContainer.id = "messageContainer" + message.id;
                    messageContainer.size = Vector2(messagesContainerAvailableSpace.x, 0.0f);
                    messageContainer.padding = Vector2(10.0f, 10.0f);
                    // NOTE: Transparent background
                    messageContainer.bgColor = Rgba(0, 0, 0, 0);
                    messageContainer.isAutoResizableY = true;
                    messageContainer.DrawContent = [this, &message](const Gui::ContainerState& state) {
                        const Vector2 messageContainerAvailableSpace = m_gui.GetAvailableSpace();

                        // MESSAGE SENDER IMAGE
                        // NOTE: Images are drawn directly over elements so anything that needs to go beside will have to be postioned manually
                        Gui::Image messageSenderImage = {};
                        messageSenderImage.textureId = m_blankImageTexture.GetId();
                        messageSenderImage.size = Vector2(messageContainerAvailableSpace.x * 0.05f, messageContainerAvailableSpace.x * 0.05f);
                        messageSenderImage.cornerRounding = 10.0f;
                        m_gui.DrawImage(messageSenderImage);

                        // MESSAGE DETAILS CONTAINER
                        Gui::Container messageDetailsContainer = {};
                        messageDetailsContainer.id = "messageDetailsContainer";
                        messageDetailsContainer.size = Vector2(messageContainerAvailableSpace.x - messageSenderImage.size.x, 0.0f);
                        messageDetailsContainer.padding = Vector2(m_gui.GetParentContainerPaddingSize().x * 0.65f, 0.0f);
                        // NOTE: Transparent background
                        messageDetailsContainer.bgColor = Rgba(0, 0, 0, 0);
                        messageDetailsContainer.isAutoResizableY = true;
                        messageDetailsContainer.DrawContent = [this, &message](const Gui::ContainerState& state) {
                            // MESSAGE SENDER FIRSTNAME TEXT
                            /**
                             * NOTES:
                             *  - Messages carry no user info so the sender is always a participant of the selected conversation
                             *  - No nullptr check because the server only accepts messages from participants and a conversation is
                             *    never drawn after it is removed
                             */
                            const UserView* messageSender = FindConversationUser(m_selectedConversationId, message.senderId);
                            
                            Gui::Text messageSenderFirstNameText = {};
                            messageSenderFirstNameText.value = messageSender->firstName;
                            m_gui.DrawText(messageSenderFirstNameText);

                            // MESSAGE CREATED AT TEXT
                            std::tm* messageCreatedAtDate = std::localtime(&message.createdAt);
                            const std::string& messageCreatedAtStringDate = asctime(messageCreatedAtDate);

                            Gui::Text messageCreatedAtText = {};
                            messageCreatedAtText.value = messageCreatedAtStringDate;
                            m_gui.DisplayInline();
                            m_gui.DrawText(messageCreatedAtText);

                            // MESSAGE TEXT
                            Gui::Text messageText = {};
                            messageText.value = message.text;
                            m_gui.DrawTextWrapped(messageText);

                        };

                        m_gui.SetPositionX(messageSenderImage.size.x + 10.0f);
                        m_gui.DrawContainer(messageDetailsContainer);

                    };

                    m_gui.DrawContainer(messageContainer);
                }

                // Before drawing content, check if we are already at the bottom
                const bool isAtBottom = m_gui.GetScrollPositionY() >= m_gui.GetMaxScrollPositionY();
                // Auto-scroll logic: only scroll if the user hasn't moved away from the bottom
                if (isAtBottom && !m_messagesScrollAnchor.HasAnchor())
                {
                    // Scrolls to the end
                    m_gui.ScrollToY(1.0f);
                }

                /**
                 * NOTES:
                 *  - Cursor Y after the last message is drawn (below it so it includes the last message height)
                 *  - Changes while messages are added or get their real height. The ScrollAnchor compares it with 
                 *    the previous frame to know when the layout has settled
                 *  - Would break if participant could leave a conversation (groups) but it is not the case right now
                 */
                const float messagesBottomY = m_gui.GetPositionY();
                m_messagesScrollAnchor.EndFrame(messagesBottomY);
                m_messagesFirstUnreadMatcher.EndFrame();

                /**
                 * NOTES:
                 *  - Loads next older page before user reaches the top
                 *  - No scroll direction check (a short history has no scrollbar
                 *    so scroll stays 0 and must still load to fill the view)
                 *  - After EndFrame() so IsSettled() covers the frame's layout
                 */
                const float olderMessagesLoadingThresholdY = messagesContainerAvailableSpace.y;
                const bool isNearTop = m_gui.GetScrollPositionY() < olderMessagesLoadingThresholdY;
                const bool hasOlderMessages = !messageHistory->nextCursor.empty();
                if (isNearTop && hasOlderMessages && !messageHistory->isLoading && m_messagesScrollAnchor.IsSettled())
                {
                    m_messageHistories.StartLoading(m_selectedConversationId);

                    MessagesApi::FindMessagesPageParams findMessagesPageParams = {};
                    findMessagesPageParams.conversationId = m_selectedConversationId;
                    findMessagesPageParams.cursor = messageHistory->nextCursor;
                    m_messagesApi.FindPage(findMessagesPageParams);
                }
            };

            m_gui.DrawContainer(messagesContainer);
        };

        m_gui.DisplayInline();
        m_gui.SetPositionX(mainWindowAvailableSpace.x * 0.25f);
        m_gui.DrawContainer(selectedConversationContainer);

        // MESSAGE TEXT INPUT CONTAINER
        Gui::Container messageTextInputContainer = {};
        messageTextInputContainer.id = "TextInputContainer";
        messageTextInputContainer.size = Vector2(mainWindowAvailableSpace.x * 0.60f, mainWindowAvailableSpace.y * 0.15f);
        messageTextInputContainer.padding = Vector2(15.0f, 15.0f);
        // NOTE: Transparent background
        messageTextInputContainer.bgColor = Rgba(0, 0, 0, 0);
        messageTextInputContainer.DrawContent = [this](const Gui::ContainerState& state) {
            const Vector2 messageTextInputContainerAvailableSpace = m_gui.GetAvailableSpace();

            // MESSAGE TEXT INPUT
            Gui::Placeholder messageTextInputPlaceholder = {};
            messageTextInputPlaceholder.color = Rgba(120, 125, 172, 255);
            if (!m_gui.AreAnyModalsOpen())
            {
                messageTextInputPlaceholder.text = "Enter message here...";
            }

            Gui::TextInput messageTextInput = {};
            messageTextInput.id = "messageTextInput";
            messageTextInput.padding = Vector2(15.0f, 15.0f);
            messageTextInput.cornerRounding = 10.f;
            messageTextInput.bgColor = Rgba(43, 50, 94, 255);
            messageTextInput.placeholder = messageTextInputPlaceholder;

            Gui::TextInputMultiline messageTextInputMultiline = {};
            messageTextInputMultiline.textInput = messageTextInput;
            messageTextInputMultiline.size = Vector2(messageTextInputContainerAvailableSpace);

            m_gui.DrawTextInputMultiline(m_messageText, messageTextInputMultiline);
        };

        m_gui.SetPositionX(mainWindowAvailableSpace.x * 0.25f);
        m_gui.SetPositionY(mainWindowAvailableSpace.y * 0.85f);
        m_gui.DrawContainer(messageTextInputContainer);

        // SEND BUTTON CONTAINER
        Gui::Container sendButtonContainer = {};
        sendButtonContainer.id = "sendButtonContainer";
        sendButtonContainer.size = Vector2(mainWindowAvailableSpace.x * 0.15f, mainWindowAvailableSpace.y * 0.15f);
        sendButtonContainer.padding = Vector2(15.0f, 15.0f);
        // NOTE: Transparent background
        sendButtonContainer.bgColor = Rgba(0, 0, 0, 0);
        sendButtonContainer.DrawContent = [this](const Gui::ContainerState& state) {
            const Vector2 sendButtonContainerAvailableSpace = m_gui.GetAvailableSpace();

            // SEND BUTTON
            Gui::Button sendButton = {};
            sendButton.label = "Send";
            sendButton.size = Vector2(sendButtonContainerAvailableSpace.x * 0.70f, sendButtonContainerAvailableSpace.y * 0.40f);
            sendButton.bgColor = Rgba(200, 30, 30, 255); // Red button
            sendButton.bgColorActive = Rgba(150, 0, 0, 255); // Darker red when active
            sendButton.bgColorHovered = Rgba(255, 100, 100, 255); // Lighter red on hover
            sendButton.cornerRounding = 10.0f;
            sendButton.isDisabled = m_messageText.empty() || m_selectedConversationId.empty();
            sendButton.OnClick = [this]() {
                HandleSendMessageButtonClicked();
            };

            m_gui.AlignCenter(sendButton.size);
            m_gui.DrawButton(sendButton);
        };

        m_gui.DisplayInline();
        m_gui.SetPositionX(mainWindowAvailableSpace.x * 0.85f);
        m_gui.DrawContainer(sendButtonContainer);
    };

    m_gui.DrawWindow(chatWindow);
}

void ChatLayer::OnUpdate()
{
    // Debounces search users
    const bool isSearchValueDebounced = m_searchUsersDebouncer.Update(m_searchUsersValue);
    if (isSearchValueDebounced)
    {
        UsersApi::SearchUsersParams searchUsersParams = {};
        searchUsersParams.search = m_searchUsersValue;
        m_usersApi.Search(searchUsersParams);
    }
}

// ***********
// * PRIVATE *
// ***********
void ChatLayer::HandleAllPresencesFound(const AllPresencesFoundEvent& allPresencesFoundEvent)
{
    m_otherUsersPresences.Set(allPresencesFoundEvent.presences);
}

void ChatLayer::HandleAllOpenPresencesFound(const AllOpenPresencesFoundEvent& allOpenPresencesFoundEvent)
{
    m_otherUsersPresences.SetAll(allOpenPresencesFoundEvent.presences);
}

void ChatLayer::HandleAllOpenConversationsFound(const AllOpenConversationsFoundEvent& allOpenConversationsFoundEvent)
{
    m_conversations = allOpenConversationsFoundEvent.conversations;

    m_messagesApi.FindAllOpenReadStates();
    m_presencesApi.FindAllOpen();
}

void ChatLayer::HandleAllOpenMessagesReadStatesFound(const AllOpenMessagesReadStatesFoundEvent& allOpenMessagesReadStatesFoundEvent)
{
    m_messagesReadStates.SetAll(allOpenMessagesReadStatesFoundEvent.messagesReadStates);

    /**
     * NOTES:
     *  - Nothing is selected at login so this is usually ignored (Find("") returns nullptr)
     *  - Sidebar rows are shown before read states arrive so the user can select a conversation in between
     *  - That selection (SelectConversation()) had no read state to capture yet so it is captured here
     *  - Ignored if a read position was already captured
     */
    const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(m_selectedConversationId);
    m_messagesFirstUnreadMatcher.Capture(messagesReadState);
}

void ChatLayer::HandleConversationClosed(const ConversationClosedEvent& conversationClosedEvent)
{
    const ConversationView& closedConversation = conversationClosedEvent.conversation;

    // Removes conversation
    for (std::size_t index = 0; index < m_conversations.size(); index++)
    {
        const ConversationView& conversation = m_conversations[index];
        if (conversation.id == closedConversation.id)
        {
            m_conversations.erase(m_conversations.begin() + index);
            break;
        }
    }

    // Removes message history
    m_messageHistories.Remove(closedConversation.id);
    // Removes read state
    m_messagesReadStates.Remove(closedConversation.id);

    // Checks if list is now empty
    if (m_conversations.empty())
    {
        m_selectedConversationId = "";
        m_messagesFirstUnreadMatcher.Reset();
        m_messagesScrollAnchor.Reset();

        return;
    }

    // Selects first conversation if deleted conversation is the selected one
    if (m_selectedConversationId == closedConversation.id)
    {
        SelectConversation(m_conversations[0].id);
    }
}

void ChatLayer::HandleConversationOpened(const ConversationOpenedEvent& conversationOpenedEvent)
{
    const ConversationView& conversation = conversationOpenedEvent.conversation;

    FindMessagesReadState(conversation.id);
    FindAllPresences(conversation.id);
    UpsertConversation(conversation);
    // NOTE: Client asked to open it so it gets the focus
    SelectConversation(conversation.id);
}

void ChatLayer::HandleConversationReopened(const ConversationReopenedEvent& conversationReopenedEvent)
{
    const ConversationView& conversation = conversationReopenedEvent.conversation;

    FindMessagesReadState(conversation.id);
    FindAllPresences(conversation.id);
    // NOTE: Reopened by someone else's message so it is added without taking the focus
    UpsertConversation(conversation);
}

void ChatLayer::HandleMessageCreated(const MessageCreatedEvent& messageCreatedEvent)
{
    const MessageView& message = messageCreatedEvent.message;

    // NOTE: A message in a conversation a user had closed comes after CONVERSATION_REOPENED so the conversation is already open again
    m_messageHistories.AppendLiveMessage(message);

    const bool isConversationDisplayed = IsConversationDisplayed(message.conversationId);
    const bool isMessageSender = message.senderId == m_authApi.GetCurrentUser()->id;
    const bool isUnread = !isConversationDisplayed && !isMessageSender;
    m_messagesReadStates.ApplyLiveMessage(message, isUnread);

    if (isConversationDisplayed && !isMessageSender)
    {
        MarkMessagesRead(message.conversationId);
    }
}

void ChatLayer::HandleMessagesMarkedRead(const MessagesMarkedReadEvent& messagesMarkedReadEvent)
{
    m_messagesReadStates.Set(messagesMarkedReadEvent.messagesReadState);
}

void ChatLayer::HandleMessagesPageFound(const MessagesPageFoundEvent& messagesPageFoundEvent)
{
    // NOTE: No history means the conversation was closed while the page was in flight
    const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(messagesPageFoundEvent.conversationId);
    if (messageHistory == nullptr)
    {
        return;
    }

    const bool isSelectedConversation = messagesPageFoundEvent.conversationId == m_selectedConversationId;
    // NOTE: Read before MergePage() overwrites nextCursor (empty before the first page merge and set after it)
    const bool isFirstPage = messageHistory->nextCursor.empty();

    // NOTE: Only an older page anchors (the first page merge goes to the bottom instead)
    if (isSelectedConversation && !isFirstPage)
    {
        m_messagesScrollAnchor.Start(messageHistory->messages.front().id);
    }

    m_messageHistories.MergePage(messagesPageFoundEvent.conversationId, messagesPageFoundEvent.messagesPage);

    // NOTE: Only the first page shows the newest messages
    if (isSelectedConversation && isFirstPage)
    {
        MarkMessagesRead(messagesPageFoundEvent.conversationId);
    }
}

void ChatLayer::HandleMessagesReadStateFound(const MessagesReadStateFoundEvent& messagesReadStateFoundEvent)
{
    const MessagesReadStateView& messagesReadState = messagesReadStateFoundEvent.messagesReadState;

    m_messagesReadStates.Set(messagesReadState);

    // NOTE: Only the selected conversation's read position is captured
    if (messagesReadState.conversationId != m_selectedConversationId)
    {
        return;
    }

    /**
     * NOTES:
     *  - An opened conversation is selected right away so its read state arrives after the selection and is captured here
     *  - A reopened conversation is not selected but its sidebar row is shown before its read state arrives so the user can 
     *    select it in between
     *  - Ignored if a read position was already captured
     *  - Safe to pass the read state address (&messagesReadState) because Capture() copies the position and does not keep the pointer
     */
    m_messagesFirstUnreadMatcher.Capture(&messagesReadState);
}

void ChatLayer::HandleLoggedOut(const LoggedOutEvent& loggedOutEvent)
{
    m_navigation.GoToLoginScreen();
}

void ChatLayer::HandleUserOffline(const UserOfflineEvent& userOfflineEvent)
{
    PresenceView presence = {};
    presence.status = PresenceViewStatus::OFFLINE;
    presence.userId = userOfflineEvent.id;
    m_otherUsersPresences.Set(presence);
}

void ChatLayer::HandleUserOnline(const UserOnlineEvent& userOnlineEvent)
{
    PresenceView presence = {};
    presence.status = PresenceViewStatus::ONLINE;
    presence.userId = userOnlineEvent.user.id;
    m_otherUsersPresences.Set(presence);
}

void ChatLayer::HandleUsersSearched(const UsersSearchedEvent& usersSearchedEvent)
{
    m_searchedUsers = usersSearchedEvent.users;
}

void ChatLayer::HandleCloseConversationButtonClicked(const std::string& conversationId)
{
    ConversationsApi::CloseConversationParams closeConversationParams = {};
    closeConversationParams.id = conversationId;
    m_conversationsApi.Close(closeConversationParams);
}

void ChatLayer::HandleLogoutButtonClicked()
{
    m_authApi.Logout();
}

void ChatLayer::HandleSendMessageButtonClicked()
{
    MessagesApi::CreateMessageParams createMessageParams = {};
    createMessageParams.conversationId = m_selectedConversationId;
    createMessageParams.text = m_messageText;
    m_messagesApi.Create(createMessageParams);

    // Resets message text after each send
    m_messageText = "";
}

// NOTE: Only opens conversation with one user for now (2 users total with the current user added by the server)
void ChatLayer::HandleSearchedUserButtonClicked(const std::string& userId)
{
    const std::vector<std::string> userIds = { userId };

    ConversationsApi::OpenConversationParams openConversationParams = {};
    openConversationParams.userIds = userIds;
    m_conversationsApi.Open(openConversationParams);
}

void ChatLayer::FindAllPresences(const std::string& conversationId)
{
    PresencesApi::FindAllPresencesParams findAllPresencesParams = {};
    findAllPresencesParams.conversationId = conversationId;
    m_presencesApi.FindAll(findAllPresencesParams);
}

const UserView* ChatLayer::FindConversationUser(const std::string& conversationId, const std::string& userId) const
{
    const ConversationView* foundConversation = nullptr;
    for (const ConversationView& conversation : m_conversations)
    {
        if (conversation.id == conversationId)
        {
            foundConversation = &conversation;
            break;
        }
    }

    if (foundConversation == nullptr)
    {
        return nullptr;
    }

    for (const ConversationUserView& foundConversationUser: foundConversation->users)
    {
        if (foundConversationUser.user.id == userId)
        {
            return &foundConversationUser.user;
        }
    }

    return nullptr;
}

void ChatLayer::FindMessagesReadState(const std::string& conversationId)
{
    MessagesApi::FindMessagesReadStateParams findMessagesReadStateParams = {};
    findMessagesReadStateParams.conversationId = conversationId;
    m_messagesApi.FindReadState(findMessagesReadStateParams);
}

PresenceViewStatus ChatLayer::FindPresenceStatusByUserId(const std::string& userId) const
{
    const UserView* currentUser = m_authApi.GetCurrentUser();
    const bool isCurrentUser = currentUser != nullptr && currentUser->id == userId;

    // NOTE: Current user presence lives in auth api and everyone else presence in m_otherUsersPresences
    const PresenceView* presence = isCurrentUser
        ? m_authApi.GetCurrentUserPresence()
        : m_otherUsersPresences.Find(userId);

    // NOTE: No presence yet
    if (presence == nullptr)
    {
        return PresenceViewStatus::OFFLINE;
    }

    return presence->status;
}

bool ChatLayer::IsConversationDisplayed(const std::string& conversationId) const
{
    const bool hasMessageHistory = m_messageHistories.Has(conversationId);

    return conversationId == m_selectedConversationId && hasMessageHistory;
}

void ChatLayer::MarkMessagesRead(const std::string& conversationId)
{
    // NOTE: No history or no messages means nothing is on the screen to mark read
    const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(conversationId);
    if (messageHistory == nullptr || messageHistory->messages.empty())
    {
        return;
    }

    MessagesApi::MarkMessagesReadParams markMessagesReadParams = {};
    markMessagesReadParams.conversationId = conversationId;
    // NOTE: History is oldest first so the newest displayed is the last one
    markMessagesReadParams.messageId = messageHistory->messages.back().id;
    m_messagesApi.MarkRead(markMessagesReadParams);
}

void ChatLayer::Reset()
{
    // Settings
    m_isSettingsDropDownMenuOpen = false;

    // search
    m_searchedUsers.clear();
    m_searchUsersValue.clear();
    m_searchUsersDebouncer.Reset();

    // Messages
    m_messageText.clear();
    m_messageHistories.Clear();
    m_messagesFirstUnreadMatcher.Reset();
    m_messagesReadStates.Clear();
    m_messagesScrollAnchor.Reset();

    // Presences
    m_otherUsersPresences.Clear();

    // Conversations
    m_conversations.clear();
    m_selectedConversationId = "";

    // Textures
    m_blankImageTexture.Destroy();
    m_closableImageTexture.Destroy();
    m_whiteLeftArrowImageTexture.Destroy();
}

void ChatLayer::SelectConversation(const std::string& conversationId)
{
    m_selectedConversationId = conversationId;
    // NOTE: A pending correction belongs to the previous conversation
    m_messagesScrollAnchor.Reset();
    m_messagesFirstUnreadMatcher.Reset();
    // NOTE: Captured before MarkMessagesRead() moves the read position
    const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(conversationId);
    m_messagesFirstUnreadMatcher.Capture(messagesReadState);

    // NOTE: Already loading or loaded so nothing to fetch
    const bool hasMessageHistory = m_messageHistories.Has(conversationId);
    if (hasMessageHistory)
    {
        MarkMessagesRead(conversationId);
        return;
    }

    // NOTE: Added before the fetch so live messages arriving while first page is in flight are kept
    m_messageHistories.Add(conversationId);

    // Fetches first messages page
    MessagesApi::FindMessagesPageParams findMessagesPageParams = {};
    findMessagesPageParams.conversationId = conversationId;
    m_messagesApi.FindPage(findMessagesPageParams);
}

void ChatLayer::UpsertConversation(const ConversationView& upsertedConversation)
{
    /**
     * NOTES:
     *  - Replaces conversation with most recent one if already listed (Open() returns the existing one for the same users)
     *  - Replaces conversation because other participants properties may have been updated (ex: name)
     */
    for (ConversationView& conversation : m_conversations)
    {
        if (conversation.id == upsertedConversation.id)
        {
            conversation = upsertedConversation;

            return;
        }
    }

    m_conversations.push_back(upsertedConversation);
}

void ChatLayer::DrawPresenceDot(const std::string& userId, const Vector2& imagePosition, const Vector2& imageSize)
{
    Gui::Circle presenceDotCircle = {};
    presenceDotCircle.diameter = std::floor(imageSize.y * 0.3f);
    presenceDotCircle.color = Rgba(128, 128, 128, 255);

    const PresenceViewStatus presenceStatus = FindPresenceStatusByUserId(userId);
    if (presenceStatus == PresenceViewStatus::ONLINE)
    {
        presenceDotCircle.color = Rgba(46, 182, 125, 255);
    }

    // NOTE: Inside the bottom right corner of the image
    const Vector2 presenceDotCircleSize = Vector2(presenceDotCircle.diameter, presenceDotCircle.diameter);
    presenceDotCircle.position = imagePosition + imageSize - presenceDotCircleSize;

    m_gui.DrawCircle(presenceDotCircle);
}
