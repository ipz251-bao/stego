#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>

using namespace std;

size_t findDataOffset(ifstream &in) {
	in.seekg(12);
	char chunkId[4];
	uint32_t chunkSize;
	while (in.read(chunkId, 4) && in.read(reinterpret_cast<char*>(&chunkSize), 4)) {
		if (string(chunkId, 4) == "data")
			return static_cast<size_t>(in.tellg());
		in.seekg(chunkSize, ios::cur);
	}
	return 44;
}

void hide(const string &inPath, const string &outPath, const string &msg) {
	ifstream in(inPath, ios::binary);
	if (!in) { cerr << "Error: cannot open input file\n"; return; }

	size_t headerSize = findDataOffset(in);
	in.seekg(0);

	vector<char> header(headerSize);
	in.read(header.data(), headerSize);

	vector<int16_t> samples;
	int16_t s;
	while (in.read(reinterpret_cast<char*>(&s), sizeof(s)))
		samples.push_back(s);

	in.close();

	string data = msg + '\0';
	size_t requiredBits = data.size() * 8;

	if (requiredBits > samples.size()) {
		cerr << "Error: message too long (" << requiredBits 
			<< " bits needed, " << samples.size() << " samples available)\n";
		return;
	}

	size_t bitIdx = 0;
	for (unsigned char c : data) {
		for (int i = 7; i >= 0; --i) {
			int bit = (c >> i) & 1;
			samples[bitIdx] = (samples[bitIdx] & ~1) | bit;
			bitIdx++;
		}
	}

	ofstream out(outPath, ios::binary);
	out.write(header.data(), headerSize);
	out.write(reinterpret_cast<const char*>(samples.data()), samples.size() * sizeof(int16_t));
	out.close();

	size_t usedSamples = requiredBits;
	cout << "Data offset: " << headerSize << " bytes\n"
		<< "Capacity: " << samples.size() << " samples (" << samples.size() / 8 << " bytes)\n"
		<< "Message: " << data.size() << " bytes\n"
		<< "Modified samples: "	<< usedSamples << "\n"
		<< "Message hidden in " << outPath << "\n";
}

string extract(const string &inPath) {
	ifstream in(inPath, ios::binary);
	if (!in) { cerr << "Error: cannot open file\n"; return ""; }

	size_t headerSize = findDataOffset(in);
	in.seekg(headerSize);

	string msg;
	unsigned char c = 0;
	int bitCount = 0;
	int16_t s;

	while (in.read(reinterpret_cast<char*>(&s), sizeof(s))) {
		c = (c << 1) | (s & 1);
		bitCount++;
		if (bitCount == 8) {
			if (c == '\0') break;
			msg += static_cast<char>(c);
			c = 0;
			bitCount = 0;
		}
	}
	in.close();
	return msg;
}

int main(int argc, char *argv[]) {
	if (argc < 3) {
		cout << "Usage:\n"
			<< "  wav-steg hide <input.wav> <output.wav> <message>\n"
			<< "  wav-steg extract <input.wav>\n";
		return 1;
	}

	string cmd = argv[1];
	if (cmd == "hide" && argc >= 5) {
		hide(argv[2], argv[3], argv[4]);
	} else if (cmd == "extract")
		cout << "Hidden message: " << extract(argv[2]) << "\n";
	else {
		cerr << "Invalid arguments\n";
		return 1;
	}
	return 0;
}
