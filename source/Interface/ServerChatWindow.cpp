#include "Window.hpp"

Window::ServerChatWindow::ServerChatWindow(QWidget *parent) : ChatWindow(parent)
{
    draw_chat();
}
void Window::ServerChatWindow::draw_chat()
{
    chat_SendStreamButton = new QPushButton;
    chat_SendStreamButton->setText("...");

    chat_StopStreamButton = new QPushButton;
    chat_StopStreamButton->setText("Stop sharing");

    chat_CurrentButton = chat_SendStreamButton;
    chat_Layout->addWidget(chat_CurrentButton, 1, 0);
}

QPushButton &Window::ServerChatWindow::get_chat_SendStreamButton()
{
    return *chat_SendStreamButton;
}

QPushButton &Window::ServerChatWindow::get_chat_StopStreamButton()
{
    return *chat_StopStreamButton;
}

void Window::ServerChatWindow::replace_StreamButton()
{
    chat_Layout->removeWidget(chat_CurrentButton);
    chat_CurrentButton->hide();
    if (chat_CurrentButton == chat_SendStreamButton)
    {
        chat_Layout->addWidget(chat_StopStreamButton, 1, 0);
        chat_CurrentButton = chat_StopStreamButton;
    }
    else
    {
        chat_Layout->addWidget(chat_SendStreamButton, 1, 0);
        chat_CurrentButton = chat_SendStreamButton;
    }
    chat_CurrentButton->show();
}
