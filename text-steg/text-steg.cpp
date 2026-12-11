#include <iostream>
#include <fstream>
#include <string>
#include <bitset>
#include <cctype>
#include <sstream>

using namespace std;

string toBin(const string &s) {
	string b;
	for (unsigned char c : s) b += bitset<8>(c).to_string();
	return b;
}

string fromBin(const string &b) {
	string s;
	for (size_t i = 0; i + 8 <= b.size(); i += 8)
		s += static_cast<char>(bitset<8>(b.substr(i, 8)).to_ulong());
	return s;
}

string caesar(string s, int shift) {
	for (char &c : s) {
		if (isalpha((unsigned char)c)) {
			char base = isupper((unsigned char)c) ? 'A' : 'a';
			c = (c - base + (shift % 26) + 26) % 26 + base;
		}
	}
	return s;
}

string readFile(const string &path) {
	ifstream in(path, ios::binary);
	stringstream ss;
	ss << in.rdbuf();
	return ss.str();
}

void writeFile(const string &path, const string &data) {
	ofstream out(path, ios::binary);
	out << data;
}

// 1. Zero-Width Characters (ZWSP = 1, ZWNJ = 0)
const string ZWSP = "\xE2\x80\x8B", ZWNJ = "\xE2\x80\x8C";

string hideZwc(const string &cover, const string &msg) {
	string b = toBin(msg), prefix;
	for (char bit : b) prefix += (bit == '1') ? ZWSP : ZWNJ;
	return prefix + cover;
}

string extractZwc(const string &stego) {
	string b;
	for (size_t i = 0; i + 2 < stego.size();) {
		if (stego.substr(i, 3) == ZWSP) { b += '1'; i += 3; }
		else if (stego.substr(i, 3) == ZWNJ) { b += '0'; i += 3; }
		else i++;
	}
	return fromBin(b);
}

// 2. Case Modification (Upper = 1, Lower = 0)
string hideCase(string cover, const string &msg) {
	string b = toBin(msg);
	size_t idx = 0;
	for (char &c : cover)
		if (isalpha((unsigned char)c) && idx < b.size())
			c = (b[idx++] == '1') ? toupper((unsigned char)c) : tolower((unsigned char)c);

	if (idx < b.size()) cerr << "Warning: cover text too short!\n";
	return cover;
}

string extractCase(const string &stego) {
	string b;
	for (char c : stego)
		if (isalpha((unsigned char)c))
			b += isupper((unsigned char)c) ? '1' : '0';
	return fromBin(b);
}

// 3. Whitespacing (Double space = 1, Single space = 0)
string hideSpace(const string &cover, const string &msg) {
	string b = toBin(msg), out;
	size_t idx = 0;
	for (char c : cover) {
		if (c == ' ' && idx < b.size())
			out += (b[idx++] == '1') ? "  " : " ";
		else out += c;
	}
	if (idx < b.size()) cerr << "Warning: not enough spaces!\n";
	return out;
}

string extractSpace(const string &stego) {
	string b;
	for (size_t i = 0; i < stego.size(); i++) {
		if (stego[i] == ' ') {
			if (i + 1 < stego.size() && stego[i + 1] == ' ') {
				b += '1';
				++i;
			}
			else b += '0';
		}
	}
	return fromBin(b);
}

// 4. Font Color HTML (#0A0A0A = 1, #000000 = 0)
string hideColor(const string &cover, const string &msg) {
	string b = toBin(msg), html = "<html><body><p>";
	size_t idx = 0;
	for (char c : cover) {
		if (c != ' ' && idx < b.size()) {
			string col = (b[idx++] == '1') ? "#0A0A0A" : "#000000";
			html += "<span style=\"color:" + col + "\">" + string(1, c) + "</span>";
		}
		else html += c;
	}
	if (idx < b.size()) cerr << "Warning: cover text too short!\n";
	return html + "</p></body></html>";
}

string extractColor(const string &html) {
	string b;
	size_t p = 0;
	while ((p = html.find("color:", p)) != string::npos) {
		string col = html.substr(p + 6, 7);
		if (col == "#0A0A0A") b += '1';
		else if (col == "#000000") b += '0';
		p += 13;
	}
	return fromBin(b);
}

int main(int argc, char *argv[]) {
	if (argc < 4) {
		cout << "Usage:\n"
			<< "  text-steg hide <zwc|case|space|color> <in_file> <out_file> <msg> [shift]\n"
			<< "  text-steg extract <zwc|case|space|color> <in_file> [shift]\n";
		return 1;
	}

	string cmd = argv[1], method = argv[2], inFile = argv[3];

	if (cmd == "hide" && argc >= 6) {
		string outFile = argv[4], msg = argv[5];
		int shift = (argc >= 7) ? stoi(argv[6]) : 0;
		if (shift) msg = caesar(msg, shift);

		string cover = readFile(inFile), res;
		if (method == "zwc") res = hideZwc(cover, msg);
		else if (method == "case") res = hideCase(cover, msg);
		else if (method == "space") res = hideSpace(cover, msg);
		else if (method == "color") res = hideColor(cover, msg);
		else { cerr << "Unknown method\n"; return 1; }

		writeFile(outFile, res);
		cout << "Binary: " << toBin(msg) << "\nSaved to " << outFile << "\n";
	} 
	else if (cmd == "extract") {
		int shift = (argc >= 5) ? stoi(argv[4]) : 0;
		string stego = readFile(inFile), msg;
		if (method == "zwc") msg = extractZwc(stego);
		else if (method == "case") msg = extractCase(stego);
		else if (method == "space") msg = extractSpace(stego);
		else if (method == "color") msg = extractColor(stego);
		else { cerr << "Unknown method\n"; return 1; }

		if (shift) msg = caesar(msg, -shift);
		cout << "Hidden message: " << msg << "\n";
	}
	return 0;
}
