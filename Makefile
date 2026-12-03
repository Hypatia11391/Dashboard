CXX := g++ -std=c++20

NATIVE := $(shell python3 -c "import site; print(site.getsitepackages()[0])")/native
IMGUI := vendor/imgui
IMPLOT := vendor/implot
RLIMGUI := vendor/rlImGui
STB_IMAGE_DIR := vendor
PORTAUDIO := vendor/portaudio
PORTAUDIO_LIB := $(PORTAUDIO)/lib/libportaudio.la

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
	-I$(STB_IMAGE_DIR) \
	-I$(PORTAUDIO)/include \
	-I.

LDFLAGS := \
    -L$(NATIVE)/ntcore/lib -Wl,-rpath,$(NATIVE)/ntcore/lib \
    -L$(NATIVE)/wpinet/lib -Wl,-rpath,$(NATIVE)/wpinet/lib \
    -L$(NATIVE)/wpiutil/lib -Wl,-rpath,$(NATIVE)/wpiutil/lib \
	-L$(NATIVE)/wpimath/lib -Wl,-rpath,$(NATIVE)/wpimath/lib \
	-L$(PORTAUDIO)/lib/ -Wl,-rpath,$(PORTAUDIO)/lib -L$(PORTAUDIO)/lib/.libs -Wl,-rpath,$(PORTAUDIO)/lib/.libs \
	-L/usr/local/lib \
	-lntcore -lwpinet -lwpiutil -lwpimath -lraylib -lportaudio

UNAME_S := $(shell uname -s)
ifneq ($(findstring Darwin,$(UNAME_S)),)
	CXXFLAGS += -I/usr/local/include
	LDFLAGS += -lglfw3 -framework Cocoa -framework OpenGL -framework IOKit -framework CoreVideo -framework QuartzCore -framework CoreAudio -framework AudioToolbox -framework AudioUnit -framework CoreServices
else
	LDFLAGS += -Wl,--disable-new-dtags
	LDFLAGS += -lglfw -lGL -ldl -lm -lpthread -lrt -lX11
endif

SRCS := main.cpp src/dashboard.cpp src/networking-server.cpp src/renderer.cpp src/recording-manager.cpp src/sound-feedback.cpp
SRCS += $(IMGUI)/imgui.cpp $(IMGUI)/imgui_demo.cpp $(IMGUI)/imgui_draw.cpp $(IMGUI)/imgui_tables.cpp $(IMGUI)/imgui_widgets.cpp
SRCS += $(IMGUI)/backends/imgui_impl_glfw.cpp $(IMGUI)/backends/imgui_impl_opengl3.cpp
SRCS += $(IMPLOT)/implot.cpp $(IMPLOT)/implot_items.cpp
SRCS += $(RLIMGUI)/rlImGui.cpp

TARGET := dashboard

OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(TARGET)
	@echo Build complete for $(TARGET)

$(PORTAUDIO)/Makefile:
	cd $(PORTAUDIO) && ./configure

$(PORTAUDIO_LIB): $(PORTAUDIO)/Makefile
	make -C $(PORTAUDIO)

# Build rules
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(TARGET): $(OBJS) $(PORTAUDIO_LIB)
	$(CXX) -o $@ $(OBJS) $(LDFLAGS)

clean:
	rm -f $(TARGET) $(OBJS)
