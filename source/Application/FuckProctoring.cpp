#include "FuckProctoring.hpp"

FuckProctoringApp::FuckProctoringApp(int argc, char *argv[], unsigned short port) : role(Role::None), app(argc, argv), window(port), network(port), capture()
{
    output = std::make_unique<unsigned char[]>(1920 * 1080);
    connect();
}

void FuckProctoringApp::connect()
{
    QObject::connect(&window, &WindowApi::response_to_connect, this, &FuckProctoringApp::connect_to_server); //+
    QObject::connect(&window, &WindowApi::send_message, this, &FuckProctoringApp::send_message);             //+
    QObject::connect(&window, &WindowApi::close_message, this, &FuckProctoringApp::close_message);           // +
    QObject::connect(&window, &WindowApi::send_stream, this, &FuckProctoringApp::send_stream);               // +-
    QObject::connect(&window, &WindowApi::stop_stream, this, &FuckProctoringApp::stop_stream);               //
    QObject::connect(&window, &WindowApi::close, this, &FuckProctoringApp::on_cross_bttn);                   // ????                    // +

    QObject::connect(&network, &NetworkApi::on_accept, this, &FuckProctoringApp::on_accept);                   //+
    QObject::connect(&network, &NetworkApi::on_success_connect, this, &FuckProctoringApp::on_success_connect); //+
    QObject::connect(&network, &NetworkApi::shutdown, this, &FuckProctoringApp::on_shutdown);                  //+
    QObject::connect(&network, &NetworkApi::show_chat, this, &FuckProctoringApp::show_chat);                   //+
    QObject::connect(&network, &NetworkApi::show_menu, this, &FuckProctoringApp::show_menu);                   //+
    QObject::connect(&network, &NetworkApi::get_message, this, &FuckProctoringApp::get_message);

    // начало отправики видео
    QObject::connect(&network, &NetworkApi::start_stream, this, &FuckProctoringApp::start_stream);
    QObject::connect(&network, &NetworkApi::send_frame_chunk, this, &FuckProctoringApp::send_frame_chunk);
}

// public slots
void FuckProctoringApp::connect_to_server()
{
    const QString &raw_ip = window.get_MenuWindow().get_menu_IpAddressLineEdit().text();
    const QString &port = window.get_MenuWindow().get_menu_PortLineEdit().text();
    if (raw_ip.isEmpty() || port.isEmpty())
    {
        std::cout << "Empty ip or port field\n";
        return;
    }
    FuckProctoringClient &client = network.get_Client();
    client.connect(raw_ip, port.toUInt());
}

void FuckProctoringApp::send_message(Window::Source src)
{
    ChatWindow *sender;
    NetworkEntity *net_sender;
    switch (src)
    {
    case (Window::Source::Client):
        sender = &window.get_ClientChatWindow();
        net_sender = &network.get_Client();
        break;
    case (Window::Source::Server):
        sender = &window.get_ServerChatWindow();
        net_sender = &network.get_Server();
    default:
        break;
    }
    Mark1 result;
    result.data = sender->get_chat_LineEdit().text().toStdString().data();
    result.type = DataType::TEXT;
    result.length = sender->get_chat_LineEdit().text().toStdString().size() + 1;
    std::unique_ptr<char[]> prepare_message;
    prepare_message.reset(result.serialize());
    net_sender->write(std::move(prepare_message), result.fullsize());
    sender->get_chat_PlainText().appendPlainText("You: " + sender->get_chat_LineEdit().text());
    sender->get_chat_LineEdit().setText("");
}

void FuckProctoringApp::close_message(Window::Source src) // мы иницировали разрыв
{
    // NetworkEntity *sender;
    FuckProctoringServer &server = network.get_Server();
    FuckProctoringClient &client = network.get_Client();
    switch (src)
    {
    case (Window::Source::Server):
        if (capture.is_streaming())
        {
            ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
            server_chat_window.replace_StreamButton();
        }
        capture.stop_capturing();
        server.write(nullptr, 0);
        break;
    case (Window::Source::Client):
        client.write(nullptr, 0);
        break;
    default:
        break;
    }
    role = Role::None;
    server.accept();
    window.show_menu();
}

void FuckProctoringApp::on_accept() // Серверная сторона принимает соединение от клиент
{
    FuckProctoringServer &server = network.get_Server();
    bool ans = window.make_dialog("Connection from...", &window.get_MenuWindow().get_menu_Widget());
    server.on_server_response(ans);
    if (ans)
    {
        ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
        server_chat_window.get_chat_PlainText().clear();
        server_chat_window.get_chat_LineEdit().clear();
        window.show_chat(Window::Source::Server);
        role = Role::Server;
    }
}

void FuckProctoringApp::on_success_connect() // Клиентская сторона инициирует соединение
{
    FuckProctoringServer &server = network.get_Server();
    ClientChatWindow &client_chat_window = window.get_ClientChatWindow();
    client_chat_window.get_chat_PlainText().clear();
    client_chat_window.get_chat_LineEdit().clear();
    role = Role::Client;
    server.server_cancel(); // Отмена слушающего интерфейса
}

void FuckProctoringApp::on_shutdown() // другая сторона иницировала разрыв
{
    FuckProctoringServer &server = network.get_Server();
    window.show_menu();
    role = Role::None;
    // если сервер закрыл соединение, а ты клиент, который смотрит порно(который ничего не отправляет, то stop_capting делать не надо)
    if (capture.is_streaming())
    {
        ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
        server_chat_window.replace_StreamButton();
    }
    capture.stop_capturing();
    server.accept();
}

void FuckProctoringApp::send_stream() // была нажата кнопка отправить видео
{
    FuckProctoringServer &server = network.get_Server();
    Mark1 result;
    result.data = nullptr;
    result.type = DataType::STREAM_START;
    result.length = 0;
    std::unique_ptr<char[]> prepare_message;
    prepare_message.reset(result.serialize());
    server.write(std::move(prepare_message), result.fullsize());
}

void FuckProctoringApp::stop_stream()
{
    capture.stop_capturing();
    ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
    server_chat_window.replace_StreamButton();
    /*
     1.Остановить поток записи видео+
     2.Остановить читающе-отправляющий поток+
     3.Очистить буфер+
     4.Очистить очередь+
     5.Заменить кнопку+
    */
}

void FuckProctoringApp::show_chat(Network::Source src)
{
    switch (src)
    {
    case (Network::Source::Server):
        window.show_chat(Window::Source::Server);
        break;
    case (Network::Source::Client):
        window.show_chat(Window::Source::Client);
        break;
    default:
        break;
    }
}

void FuckProctoringApp::show_menu()
{
    MenuWindow &menuWindow = window.get_MenuWindow();
    menuWindow.get_menu_IpAddressLineEdit().clear();
    menuWindow.get_menu_PortLineEdit().clear();
    window.show_menu();
}

void FuckProctoringApp::get_message(Network::Source src, const QString &message)
{
    ChatWindow *sender;
    switch (src)
    {
    case (Network::Source::Server):
        sender = &window.get_ServerChatWindow();
        break;
    case (Network::Source::Client):
        sender = &window.get_ClientChatWindow();
        break;
    default:
        break;
    }
    sender->get_chat_PlainText().appendPlainText("Anonym: " + message);
}

void FuckProctoringApp::start_stream()
{
    FuckProctoringClient &client = network.get_Client();
    bool ans = window.make_dialog("Server wanst to share the screen", &window.get_ClientChatWindow().get_chat_Widget());
    client.on_client_responce(ans);
}

void FuckProctoringApp::send_frame_chunk() // сервер вызывает
{

    // Замена кнопок
    ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
    server_chat_window.replace_StreamButton();
    //
    capture.start_capturing();
    auto handler = [this]()
    {
        bool pop_result;
        Queue<Packet> &queue = capture.get_queue();
        Buffer &buffer = capture.get_buffer();
        while (true)
        {

            Packet new_packet;
            pop_result = queue.pop_or_wait(new_packet);
            if (pop_result)
            {
                buffer.read(output.get(), new_packet.offset, new_packet.size);
                continue;
            }
            break;
        }
    };
    read_frame_bytes = std::thread(handler);
    read_frame_bytes.detach();
}

void FuckProctoringApp::on_cross_bttn()
{
    // Аккуратное завершение стримингового потока
    FuckProctoringServer &server = network.get_Server();
    FuckProctoringClient &client = network.get_Client();
    switch (role)
    {
    case (Role::Server):
        if (capture.is_streaming())
        {
            ServerChatWindow &server_chat_window = window.get_ServerChatWindow();
            server_chat_window.replace_StreamButton();
        }
        capture.stop_capturing();
        server.write(nullptr, 0);
        break;
    case (Role::Client):
        client.write(nullptr, 0);
        break;
    default:
        break;
    }
}

// void FuckProctoringApp::frame_ready(unsigned int outsize)
// {
//     // std::atomic<bool> &read_flag = capture.get_atomic();
//     // read_flag.store(false);
//     // std::cout << "read data\n";
//     // std::this_thread::sleep_for(std::chrono::milliseconds(500)); // обработка!!
//     // read_flag.store(true);
// }

// void FuckProctoringApp::client_get_video(const QByteArray &_video)
// {
//     video = _video;
//     QMediaPlayer &chat_MediaPlayer = client_window.get_chat_MediaPlayer();
//     chat_MediaPlayer.stop();
//     chat_MediaPlayer.setSourceDevice(nullptr, QUrl());
//     if (qbuffer.isOpen())
//     {
//         qbuffer.close();
//     }
//     qbuffer.setBuffer(&video);
//     qbuffer.open(QBuffer::ReadOnly);
//     chat_MediaPlayer.setSourceDevice(&qbuffer, QUrl("memory://video.mp4"));
//     chat_MediaPlayer.play();
// }

// public
int FuckProctoringApp::start()
{
    return app.exec();
}
