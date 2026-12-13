CXX := g++
IMGUI_DIR := ../third_party/imgui
IMGUI_OBJ_DIR := $(IMGUI_DIR)/build
INCLUDES := -Iinclude -Ithird_party -I$(IMGUI_DIR) -I$(IMGUI_DIR)/backends

IMGUI_OBJS := \
	$(IMGUI_OBJ_DIR)/imgui.o \
	$(IMGUI_OBJ_DIR)/imgui_draw.o \
	$(IMGUI_OBJ_DIR)/imgui_tables.o \
	$(IMGUI_OBJ_DIR)/imgui_widgets.o \
	$(IMGUI_OBJ_DIR)/imgui_impl_glfw.o \
	$(IMGUI_OBJ_DIR)/imgui_impl_opengl2.o

CORE_SRCS := src/Texture.cpp src/Renderer.cpp
APP_SRCS := $(CORE_SRCS) src/GLDisplay.cpp src/main.cpp
TEST_SRCS := $(CORE_SRCS) tests/test_parque.cpp

DEBUG_FLAGS := -std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer
RELEASE_FLAGS := -std=c++17 -O3 -march=native -fopenmp -DNDEBUG -Wall -Wextra
IMGUI_FLAGS := -std=c++17 -O2 -DNDEBUG

GUI_LIBS := -lglfw -lGL -ldl -lpthread -lm
TEST_LIBS := -lgtest -lgtest_main -pthread

.PHONY: all debug release test clean

all: release

$(IMGUI_OBJ_DIR):
	mkdir -p $(IMGUI_OBJ_DIR)

$(IMGUI_OBJ_DIR)/%.o: $(IMGUI_DIR)/%.cpp | $(IMGUI_OBJ_DIR)
	$(CXX) $(IMGUI_FLAGS) $(INCLUDES) -c $< -o $@

$(IMGUI_OBJ_DIR)/%.o: $(IMGUI_DIR)/backends/%.cpp | $(IMGUI_OBJ_DIR)
	$(CXX) $(IMGUI_FLAGS) $(INCLUDES) -c $< -o $@

release: $(IMGUI_OBJS)
	$(CXX) $(RELEASE_FLAGS) $(INCLUDES) $(APP_SRCS) $(IMGUI_OBJS) -o teste_parque $(GUI_LIBS)

debug: $(IMGUI_OBJS)
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) $(APP_SRCS) $(IMGUI_OBJS) -o teste_parque_debug $(GUI_LIBS)

test:
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) $(TEST_SRCS) -o test_parque $(TEST_LIBS)
	./test_parque

clean:
	rm -f teste_parque teste_parque_debug test_parque preview.ppm preview.png
