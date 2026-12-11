.PHONY: all clean

T := text-steg

all: $(T).cpp
	mkdir -p out
	g++ -std=c++17 -Wall -o out/$(T) $(T).cpp

clean:
	rm -rf out/
