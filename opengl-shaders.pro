QT += core gui widgets opengl openglwidgets
CONFIG += c++17

TARGET = opengl-shaders
TEMPLATE = app

win32: LIBS += -lopengl32 -lglu32

# GLM's gtx headers must be switched on explicitly
DEFINES += GLM_ENABLE_EXPERIMENTAL

INCLUDEPATH += src
# Put GLM in include/glm, or install it with Homebrew on a Mac
INCLUDEPATH += include
macx: INCLUDEPATH += /opt/homebrew/include /usr/local/include

RESOURCES += resources.qrc

SOURCES += \
    src/camera.cpp \
    src/controls.cpp \
    src/drawable.cpp \
    src/framebuffer.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/mesh.cpp \
    src/mygl.cpp \
    src/mygl_debugging_functions.cpp \
    src/quad.cpp \
    src/shaderprogram.cpp \
    src/texture.cpp \
    src/tiny_obj_loader.cc \
    src/utils.cpp

HEADERS += \
    src/camera.h \
    src/controls.h \
    src/drawables.h \
    src/framebuffer.h \
    src/mainwindow.h \
    src/mygl.h \
    src/shaderprogram.h \
    src/texture.h \
    src/tiny_obj_loader.h \
    src/utils.h

FORMS += \
    src/controls.ui \
    src/mainwindow.ui
