# ─────────────────────────────────────────────────────────────
#  Makefile – Multi-Process Customer Service System (OS Project)
# ─────────────────────────────────────────────────────────────

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall

IMGUI_DIR = imgui

SOURCES = main.cpp \
	$(IMGUI_DIR)/imgui.cpp \
	$(IMGUI_DIR)/imgui_draw.cpp \
	$(IMGUI_DIR)/imgui_tables.cpp \
	$(IMGUI_DIR)/imgui_widgets.cpp \
	$(IMGUI_DIR)/backends/imgui_impl_sdl2.cpp \
	$(IMGUI_DIR)/backends/imgui_impl_opengl3.cpp

INCLUDES = \
	-I$(IMGUI_DIR) \
	-I$(IMGUI_DIR)/backends \
	$(shell sdl2-config --cflags)

LIBS = $(shell sdl2-config --libs) -lGL -ldl -lpthread

TARGET = customer_service

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SOURCES) $(LIBS) -o $(TARGET)

clean:
	rm -f $(TARGET)

run: all
	./$(TARGET)

.PHONY: all clean run
