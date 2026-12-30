NAME = FYL-CR-8000
FILES_DSP = Plugin.cpp
DPF ?= ../DPF
ifeq ($(EDITOR_WEB),1)
FILES_UI = Editor.cpp
UI_TYPE = webview
export USE_WEB_VIEW = true
export BUILD_DIR_SUFFIX = -fylweb
DPF_BUILD_DIR = ../build/editor
DPF_TARGET_DIR = ../bin/editor
endif
include $(DPF)/Makefile.plugins.mk
all: vst3 clap jack
ifeq ($(EDITOR_WEB),1)
BUILD_CXX_FLAGS += -DFYL_EDITOR
endif
