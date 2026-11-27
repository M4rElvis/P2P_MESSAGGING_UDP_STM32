#define WIN32_LEAN_AND_MEAN

#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

int main(int argc, char *argv[])
{

    // 1. Pastikan IP tujuan diberikan
    // if (argc != 2) {
    //     cout << "Cara penggunaan: p2p_chat.exe <IP_Teman>\n";
    //     return 1;
    // }
    // Memeriksa jumlah argumen
    if (argc != 4)
    {
        cout << "Cara penggunaan:\n";
        cout << "p2p_chat.exe <IP_Tujuan> <Port_Lokal> <Port_Tujuan>\n";
        return 1;
    }

    // Mengambil nomor port dari argumen
    int localPort;
    int remotePort;

    try
    {
        localPort = stoi(argv[2]);
        remotePort = stoi(argv[3]);
    }
    catch (...)
    {
        cout << "Nomor port harus berupa angka!\n";
        return 1;
    }

    // Memeriksa rentang nomor port
    if (localPort < 1 || localPort > 65535 ||
        remotePort < 1 || remotePort > 65535)
    {

        cout << "Port harus berada antara 1 sampai 65535!\n";
        return 1;
    }

    // 2. Mengaktifkan Winsock
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "Gagal mengaktifkan Winsock!\n";
        return 1;
    }

    // 3. Membuat socket UDP
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (sock == INVALID_SOCKET)
    {
        cout << "Gagal membuat socket!\n";
        WSACleanup();
        return 1;
    }

    // 4. Menentukan alamat lokal
    sockaddr_in localAddr{};

    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(static_cast<u_short>(localPort));
    localAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    // 5. Mengikat socket ke port 5000
    if (bind(sock, (sockaddr *)&localAddr,
             sizeof(localAddr)) == SOCKET_ERROR)
    {

        cout << "Gagal menggunakan port 5000!\n";

        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // 6. Menentukan alamat komputer tujuan
    sockaddr_in remoteAddr{};

    remoteAddr.sin_family = AF_INET;
    remoteAddr.sin_port = htons(static_cast<u_short>(remotePort));

    if (InetPtonA(AF_INET, argv[1],
                  &remoteAddr.sin_addr) != 1)
    {

        cout << "IP tujuan tidak valid!\n";

        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Timeout agar thread penerima bisa berhenti dengan aman
    DWORD timeout = 500;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (const char *)&timeout, sizeof(timeout));

    atomic<bool> running(true);

    // 7. THREAD PENERIMA PESAN
    thread receiver([&]()
                    {

        char buffer[1024];

        while (running) {

            sockaddr_in senderAddr{};
            int senderLen = sizeof(senderAddr);

            int bytesReceived = recvfrom(
                sock,
                buffer,
                sizeof(buffer) - 1,
                0,
                (sockaddr*)&senderAddr,
                &senderLen
            );

            if (bytesReceived == SOCKET_ERROR) {

                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT) {
                    continue;
                }

                if (running) {
                    cout << "\nGagal menerima pesan!\n";
                }

                break;
            }

            // Mengakhiri data agar menjadi string C
            buffer[bytesReceived] = '\0';

            char senderIP[INET_ADDRSTRLEN]{};

            InetNtopA(
                AF_INET,
                &senderAddr.sin_addr,
                senderIP,
                sizeof(senderIP)
            );

            cout << "\n[Pesan dari " << senderIP << "] "
                 << buffer << endl;

            cout << "> " << flush;
        } });

    cout << "================================\n";
    cout << "       P2P UDP MESSAGING        \n";
    cout << "================================\n";
    cout << "IP tujuan: " << argv[1] << endl;
    cout << "Port lokal: " << localPort << endl;
    cout << "Port tujuan: " << remotePort << endl;
    cout << "Ketik /quit untuk keluar.\n";
    cout << "--------------------------------\n";

    // 8. BAGIAN PENGIRIM PESAN
    string message;

    while (running)
    {

        cout << "> ";

        if (!getline(cin, message))
        {
            break;
        }

        // Perintah keluar
        if (message == "/quit")
        {
            break;
        }

        // Abaikan pesan kosong
        if (message.empty())
        {
            continue;
        }

        // Batasi pesan sesuai ukuran buffer penerima
        if (message.size() > 1023)
        {
            cout << "Pesan terlalu panjang! Maksimal 1023 karakter.\n";
            continue;
        }

        int sent = sendto(
            sock,
            message.c_str(),
            static_cast<int>(message.size()),
            0,
            (sockaddr *)&remoteAddr,
            sizeof(remoteAddr));

        if (sent == SOCKET_ERROR)
        {
            cout << "Gagal mengirim pesan!\n";
        }
    }

    // 9. Menghentikan program dengan aman
    running = false;

    receiver.join();

    closesocket(sock);
    WSACleanup();

    cout << "Chat ditutup.\n";

    return 0;
}
