.PHONY: all clean bmp text wav

PROJECTS := bmp-steg text-steg wav-steg

all: bmp text wav

bmp:
	$(MAKE) -C bmp-steg

text:
	$(MAKE) -C text-steg

wav:
	$(MAKE) -C wav-steg

clean:
	@for dir in $(PROJECTS); do \
		$(MAKE) -C $$dir clean; \
	done
