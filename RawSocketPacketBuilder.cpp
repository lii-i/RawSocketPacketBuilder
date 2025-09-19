#include <winsock2.h>     
#include <ws2tcpip.h>     
#include <iostream> 
#include<cmath>


#pragma comment(lib, "ws2_32.lib")
using namespace std;



struct h_IPV4 {
	uint8_t version_ihl;			
	uint8_t tos;					
	uint16_t tot_len;				
	uint16_t id;					
	uint16_t frag_off;				
	uint8_t ttl;					
	uint8_t protocol;				
	uint16_t check;					
	uint32_t saddr;					
	uint32_t daddr;					
};

struct tcp {
	uint16_t s_port;
	uint16_t d_port;
	uint32_t Seq_number;
	uint32_t ACK_number;
	unsigned int data_offset : 4;
	unsigned int Reserved : 3;
	unsigned int Control_flags : 9;
	uint16_t w_size;
	uint16_t check;
	uint16_t u_pointer;

};

struct second_headerTCP {
	uint32_t saddr;
	uint32_t daddr;
	uint8_t reserved;
	uint8_t protocol;
	uint16_t tcp_lenght;
};

struct package {
	h_IPV4 header_ip;
	string segment;
};

int perevod(string bit, int system_SC) {
	int output;
	if (system_SC == 10) {
		output = 0;

		for (int i = 0; i < bit.length(); i++) {
			output += (bit[i] - 48) * pow(2, bit.length() - 1 - i);
		}

		return output;
	}

	// можно будет добавить перевод в разные системы
}

template <typename uintx_t>
uintx_t to_big_endian(uintx_t num) {

	if (sizeof(uintx_t) == 1) {
		return num;
	}

	num = (num >> sizeof(uintx_t) * 4) | (num << sizeof(uintx_t) * 4);


	if (sizeof(uintx_t) == 2) {
		return num;
	}

	uint16_t* tmp = reinterpret_cast<uint16_t*>(&num);

	for (int i = 0; i < sizeof(num) / 2; i++) {
		tmp[i] = (tmp[i] >> 8) | (tmp[i] << 8);
	}

	return num;
}


uint16_t calculate_checksum(const h_IPV4* header) {
	uint32_t checksum = 0;
	const uint16_t* header_ptr = reinterpret_cast<const uint16_t*>(header);

	
	size_t length = sizeof(h_IPV4) / 2;

	// Суммируем 16-битные слова
	for (size_t i = 0; i < length; ++i) {
		
		if (i == 5) continue;  

		checksum += header_ptr[i];

		
		if (checksum > 0xFFFF) {
			checksum = (checksum & 0xFFFF) + (checksum >> 16);
		}
	}

	// Инвертируем биты результата
	checksum = ~checksum & 0xFFFF;

	return static_cast<uint16_t>(checksum);
}

uint16_t calculate_checksum(const tcp& header, const second_headerTCP& sec_header) {
	uint32_t checksum = 0;

	// Обработка псевдозаголовка
	const uint16_t* sec_header_ptr = reinterpret_cast<const uint16_t*>(&sec_header);
	size_t sec_header_length = sizeof(second_headerTCP) / 2;

	for (size_t i = 0; i < sec_header_length; ++i) {
		checksum += sec_header_ptr[i];
		// Если сумма превышает 16 бит, добавляем переносимые биты
		if (checksum > 0xFFFF) {
			checksum = (checksum & 0xFFFF) + (checksum >> 16);
		}
	}

	// Обработка заголовка TCP
	const uint16_t* header_ptr = reinterpret_cast<const uint16_t*>(&header);
	size_t header_length = sizeof(tcp) / 2;

	for (size_t i = 0; i < header_length; ++i) {
		
		if (i == 5) continue;  

		checksum += header_ptr[i];
		// Если сумма превышает 16 бит, добавляем переносимые биты
		if (checksum > 0xFFFF) {
			checksum = (checksum & 0xFFFF) + (checksum >> 16);
		}
	}

	// Инвертируем биты результата
	checksum = ~checksum & 0xFFFF;

	return static_cast<uint16_t>(checksum);
}

void connect() { // понадобиться в будущем, для 3-х строннего рукапажатия

}

package forming_package(string command, sockaddr_in source_addr, sockaddr_in dest_addr) {
	string segment = "";
	if (command.size() / 1300 <= 1) {
		package package;
		memset(&package, 0, sizeof(package));

		segment = command;
		// заполенение полей ip-заголовка
		h_IPV4 header_ip;
		memset(&header_ip, 0, sizeof(header_ip));
		header_ip.version_ihl = 69;
		header_ip.tos = 0;
		header_ip.id = to_big_endian(static_cast<uint16_t>(1));
		header_ip.frag_off = 0;
		header_ip.ttl = 64;
		header_ip.protocol = 253;
		header_ip.check = 0;
		header_ip.saddr = source_addr.sin_addr.s_addr;//уже храниться в порядке big-endian
		header_ip.daddr = dest_addr.sin_addr.s_addr;

		uint16_t tl = static_cast<uint16_t>(sizeof(h_IPV4)) + static_cast<uint16_t>(segment.size());
		

		header_ip.tot_len = to_big_endian(tl);

		header_ip.check = calculate_checksum(&header_ip);

		//заполнение полей tcp-заголовка. Сделаю потом
		tcp header_tcp;
		memset(&header_tcp, 0, sizeof(header_tcp));
		/*header_tcp.s_port = source_addr.sin_port;
		header_tcp.d_port = dest_addr.sin_port;
		header_tcp.Seq_number = 1;
		header_tcp.ACK_number = 0;
		header_tcp.data_offset = 5;
		header_tcp.Reserved = 0;
		header_tcp.Control_flags = perevod("000011000",10);
		header_tcp.w_size = 5000;
		header_tcp.u_pointer = 0;
		header_tcp.check = 0;*/

		second_headerTCP sec_header;
		memset(&sec_header, 0, sizeof(sec_header));
		/*sec_header.saddr = header_ip.saddr;
		sec_header.daddr = header_ip.daddr;
		sec_header.reserved = 0;
		sec_header.protocol = header_ip.protocol;
		sec_header.tcp_lenght = 20 + segment.length();

		header_tcp.check = calculate_checksum(header_tcp, sec_header);*/

		//заполнение структуры package и возврат пакета
		package.header_ip = header_ip;
		//package.header_tcp = header_tcp;
		package.segment = segment;

		return package;

	}
	else {




	}
}

int main() {

	WSADATA wsaData; // автоматически подгружаются данные о текущей реализации сокетов
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		return 1;
	}

	SOCKET sock = socket(AF_INET, SOCK_RAW, IPPROTO_RAW); 

	if (sock == INVALID_SOCKET) {
		cout << "Fail in create socket." << endl;
		return 1;
	}

	sockaddr_in source_addr; 

	//заполенние полей переменной
	source_addr.sin_family = AF_INET;
	source_addr.sin_port = htons(25443);
	if (inet_pton(AF_INET, "127.0.0.1", &source_addr.sin_addr) <= 0) {
		cout << "Invalid address/ Address not supported" << endl;
		closesocket(sock);
		WSACleanup();
		return 1;
	}

	
	if (bind(sock, (struct sockaddr*)&source_addr, sizeof(source_addr)) < 0) {
		cout << "Fail on bind" << WSAGetLastError() << endl;
		closesocket(sock);
		WSACleanup();
		return 1;
	}

	sockaddr_in dest_addr; 

	//заполенние полей
	dest_addr.sin_family = AF_INET;
	cout << "Input destination addres" << endl;
	string d_addres;
	cin >> d_addres;
	int port;
	cout << "input port" << endl;
	cin >> port;
	dest_addr.sin_port = htons(port);
	if (inet_pton(AF_INET, d_addres.c_str(), &dest_addr.sin_addr) <= 0) {
		cout << "Invalid address/ Address not supported" << endl;
		closesocket(sock);
		WSACleanup();
		return 1;
	}

	//настраиваем сокет, чтобы я мог формировать ip-заголовки в ручную
	int IP_HDRINCL_opt = 1;
	setsockopt(sock, IPPROTO_IP, IP_HDRINCL, (const char*)&IP_HDRINCL_opt, sizeof(IP_HDRINCL_opt));

	/*if (connect(sock, (const sockaddr*)&dest_addr, sizeof(dest_addr)) != 0) { можно использовать эту функцию, чтобы установить соединение с определенным
		cout << "Invalid address/ Address not supported" << endl; ip и портом и не впиывать его постоянно в функцию sendto(). Тогда можно не писать функцию bind()
		closesocket(sock);
		WSACleanup();
		return 1;
	};*/

	while (true) {
		cout << "Write command" << endl;
		string command;
		cin >> command;

		package package = forming_package(command, source_addr, dest_addr);
		if (package.header_ip.check == 0) {
			closesocket(sock);
			WSACleanup();
		}

		size_t pc_size = sizeof(package.header_ip) + package.segment.size();
		char* message = new char[pc_size];

		memset(message, 0, pc_size);
		memcpy(message, &package.header_ip, sizeof(package.header_ip));
		memcpy(message + sizeof(package.header_ip), package.segment.data(), package.segment.size());

		if (sendto(sock, message, pc_size, 0, (sockaddr*)&dest_addr, sizeof(dest_addr)) == SOCKET_ERROR) {
			cout << "SEND ERROR: " << WSAGetLastError() << endl;
			closesocket(sock);
			WSACleanup();
			delete[] message;
			return 1;
		}
		else {
			printf("Packet Sent\n");
		}
		delete[] message;

	}
	WSACleanup();
	return 0;
}