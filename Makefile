CXX := g++ -std=c++20

NATIVE := $(shell python3 -c "import site; print(site.getsitepackages()[0])")/native
IMGUI := vendor/imgui
IMPLOT := vendor/implot
RLIMGUI := vendor/rlImGui
VENDOR_RAYLIB := vendor/raylib
RAYLIB_DEP :=

CXXFLAGS := -O2 \
    -I$(NATIVE)/ntcore/include \
    -I$(NATIVE)/wpiutil/include \
    -I$(NATIVE)/wpinet/include \
    -I$(NATIVE)/wpimath/include \
    -I$(NATIVE)/wpilib/include \
    -I$(NATIVE)/wpihal/include \
	-I$(IMGUI) -I$(IMGUI)/backends \
	-I$(IMPLOT) \
	-I$(RLIMGUI) \
	-Ivendor \
	-I.

LDFLAGS := \
    -L$(NATIVE)/ntcore/lib -Wl,-rpath,$(NATIVE)/ntcore/lib \
    -L$(NATIVE)/wpinet/lib -Wl,-rpath,$(NATIVE)/wpinet/lib \
    -L$(NATIVE)/wpiutil/lib -Wl,-rpath,$(NATIVE)/wpiutil/lib \
	-L$(NATIVE)/wpimath/lib -Wl,-rpath,$(NATIVE)/wpimath/lib \
	-lntcore -lwpinet -lwpiutil -lwpimath

UNAME_S := $(shell uname -s)
ifneq ($(findstring Darwin,$(UNAME_S)),)  # MacOS
	CXXFLAGS += -I/usr/local/include -I$(VENDOR_RAYLIB)/src  # Using vendor raylib for macos and global system raylib for linux
	RAYLIB_DEP += $(VENDOR_RAYLIB)/src/libraylib.a
	LDFLAGS += -lglfw3 -framework Cocoa -framework OpenGL -framework IOKit -framework CoreVideo -framework QuartzCore
else
	LDFLAGS += -Wl,--disable-new-dtags
	LDFLAGS += -L/usr/local/lib -lglfw -lGL -ldl -lm -lpthread -lrt -lX11 -lraylib
endif

SRCS := main.cpp src/dashboard.cpp src/networking-server.cpp src/renderer.cpp src/recording-manager.cpp
SRCS += $(IMGUI)/imgui.cpp $(IMGUI)/imgui_demo.cpp $(IMGUI)/imgui_draw.cpp $(IMGUI)/imgui_tables.cpp $(IMGUI)/imgui_widgets.cpp
SRCS += $(IMGUI)/backends/imgui_impl_glfw.cpp $(IMGUI)/backends/imgui_impl_opengl3.cpp
SRCS += $(IMPLOT)/implot.cpp $(IMPLOT)/implot_items.cpp
SRCS += $(RLIMGUI)/rlImGui.cpp

TARGET := dashboard

OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(TARGET)
	@echo Build complete for $(TARGET)

# Build rules
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(RAYLIB_DEP):
	make -C $(VENDOR_RAYLIB)/src

$(TARGET): $(OBJS) $(RAYLIB_DEP)
	$(CXX) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET) $(OBJS)
