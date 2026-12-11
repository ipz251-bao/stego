#include <iostream>
#include <fstream>
#include <string>
using namespace std;

void hide(const string &i, const string &o, const string &m) {
	ifstream in(i, ios::binary);
	ofstream out(o, ios::binary);
	char h[54];
	in.read(h, 54);
	out.write(h, 54);
	string data = m + '\0';
	char byte;
	for (char c : data) {
		for (int i = 7; i >= 0; i--) {
			in.read(&byte, 1);
			byte = (byte & 0xFE) | ((c >> i) & 1);
			out.write(&byte, 1);
		}
	}
	while (in.read(&byte, 1)) out.write(&byte, 1);
	in.close();
	out.close();
}

string extract(const string &i) {
	ifstream in(i, ios::binary);
	in.seekg(54);
	string m;
	char byte;
	char c = 0;
	int bitCount = 0;
	while (in.read(&byte, 1)) {
		c = (c << 1) | (byte & 1);
		bitCount++;
		if (bitCount == 8) {
			if (c == '\0') break;
			m += c;
			c = 0;
			bitCount = 0;
		}
	}
	in.close();
	return m;
}

int main(int argc, char *argv[]) {
	if (argc < 3) {
		cout << "Usage:\n"
		     << "  bmp-steg hide <input.bmp> [output.bmp] <message>\n"
		     << "  bmp-steg extract <input.bmp>\n";
		return 1;
	}
	string command = argv[1];
	if (command == "hide") {
		string input = argv[2];
		
		string output = "out.bmp";
		string message;
		
		if (argc == 4) message = argv[3];
		else if (argc >= 5) {
			output = argv[3];
			message = argv[4];
		}
		else {
			cerr << "Error: message is required.\n";
			return 1;
		}
		hide(input, output, message);
	}
	else if (command == "extract") {
		string input = argv[2];
		cout << "Hidden message: "
		     << extract(input) << endl;
	}
	else {
		cerr << "Unknown command: " << command << endl;
		return 1;
	}
	return 0;
}

