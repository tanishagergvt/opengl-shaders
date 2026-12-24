#include "mygl.h"
#include <QDir>
#include <string.h>
#include <string>
#include <iostream>
#include "utils.h"
#include <tiny_obj_loader.h>

MyGL::MyGL(QWidget *parent)
    : QOpenGLWidget(parent),
      currTime(0.f),
      vao(0),
      progLambert(&glContext),
      progBlinnPhong(&glContext),
      progMatcap(&glContext),
      progMelt(&glContext),
      progPostProcessNoOp(&glContext),
      progPostProcessSobel(&glContext),
      progPostProcessBlur(&glContext),
      progPostProcessRetro(&glContext),
      progPostProcessConway(&glContext),
      selectedSurfaceShader(&progLambert),
      selectedPostProcessShader(&progPostProcessNoOp),
      meshDrawable(&glContext, ":/models/snowman.obj"),
      quadDrawable(&glContext),
      postProcessFrameBuffer(&glContext, this->width(), this->height(), this->devicePixelRatio()),
      // Two offscreen textures for Conway ping-pong simulation state.
      conwayFrameBufferA(&glContext, this->width(), this->height(), this->devicePixelRatio()),
      conwayFrameBufferB(&glContext, this->width(), this->height(), this->devicePixelRatio()),
      // Track which Conway buffer is currently the "read" state.
      m_conwayReadIsA(true),
      // Cache camera pose so movement can reset the simulation.
      m_prevCameraEye(0.f, 0.f, 0.f),
      m_prevCameraTarget(0.f, 0.f, 0.f),
      // Frame counter used to control Conway step cadence.
      m_conwayFrameCounter(0),
      meshTexture(&glContext),
      bgTexture(&glContext),
      matcapTextures(),
      currentMatcapTex(nullptr),
      camera(width(), height()),
      m_mousePosPrev()
{
    // Allow Qt to trigger mouse events
    // even when a mouse button is not held.
    setMouseTracking(true);

    connect(&timer, SIGNAL(timeout()), this, SLOT(tick()));
    // Tell the timer to redraw 60 times per second
    timer.start(16);
    m_prevCameraEye = camera.eye;
    m_prevCameraTarget = camera.target;
}

MyGL::~MyGL(){}

void MyGL::tick() {
    ++currTime;
    update();
}

void MyGL::initializeGL() {
    // Create an OpenGL context using Qt's
    // QOpenGLFunctions class.
    // If you were programming in a non-Qt context
    // you might use GLEW (GL Extension Wrangler)
    // or GLFW (Graphics Library Framework) instead.
    glContext.initializeOpenGLFunctions();
    // Print out some information about the current OpenGL context
    debugContextVersion();
    // Create a Vertex Array Object so that we can render
    // our geometry using Vertex Buffer Objects.
    glContext.glGenVertexArrays(1, &vao);
    // We have to have a VAO bound in OpenGL 3.2 Core.
    // But if we're not using multiple VAOs, we
    // can just bind one once.
    glContext.glBindVertexArray(vao);

    progLambert.createAndCompileShaderProgram(":/shaders/lambert.vert.glsl",
                                              ":/shaders/lambert.frag.glsl");
    printGLErrorLog();
    progBlinnPhong.createAndCompileShaderProgram(":/shaders/blinn_phong.vert.glsl",
                                                 ":/shaders/blinn_phong.frag.glsl");
    printGLErrorLog();
    progMatcap.createAndCompileShaderProgram(":/shaders/matcap.vert.glsl",
                                             ":/shaders/matcap.frag.glsl");
    printGLErrorLog();
    progMelt.createAndCompileShaderProgram(":/shaders/melt.vert.glsl",
                                                    ":/shaders/melt.frag.glsl");
    printGLErrorLog();

    progPostProcessNoOp.createAndCompileShaderProgram(":/shaders/passthrough.vert.glsl",
                                                      ":/shaders/no_op.frag.glsl");
    printGLErrorLog();
    progPostProcessSobel.createAndCompileShaderProgram(":/shaders/passthrough.vert.glsl",
                                                       ":/shaders/sobel.frag.glsl");
    printGLErrorLog();
    progPostProcessBlur.createAndCompileShaderProgram(":/shaders/passthrough.vert.glsl",
                                                      ":/shaders/blur.frag.glsl");
    printGLErrorLog();
    progPostProcessRetro.createAndCompileShaderProgram(":/shaders/passthrough.vert.glsl",
                                                        ":/shaders/retro.frag.glsl");
    printGLErrorLog();
    // Dedicated Conway post-process shader.
    progPostProcessConway.createAndCompileShaderProgram(":/shaders/passthrough.vert.glsl",
                                                        ":/shaders/conway.frag.glsl");
    printGLErrorLog();

    meshDrawable.initializeAndBufferGeometryData();
    printGLErrorLog();
    quadDrawable.initializeAndBufferGeometryData();
    printGLErrorLog();

    postProcessFrameBuffer.create();
    // Allocate both Conway state buffers once during init.
    conwayFrameBufferA.create();
    conwayFrameBufferB.create();
    printGLErrorLog();

    QString texturePath = ":/textures/snowman.png";
    meshTexture.create(texturePath.toStdString().c_str());
    texturePath = ":/textures/background.png";
    bgTexture.create(texturePath.toStdString().c_str());

    createMatcapTextures();

    // Enable depth sorting in the GL pipeline
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
}

void MyGL::resizeGL(int w, int h) {
    postProcessFrameBuffer.resize(w, h, this->devicePixelRatio());
    // Keep Conway state buffers matched to viewport size.
    conwayFrameBufferA.resize(w, h, this->devicePixelRatio());
    conwayFrameBufferB.resize(w, h, this->devicePixelRatio());
    // Recreate FBO attachments after resize.
    postProcessFrameBuffer.destroy();
    conwayFrameBufferA.destroy();
    conwayFrameBufferB.destroy();
    postProcessFrameBuffer.create();
    conwayFrameBufferA.create();
    conwayFrameBufferB.create();
    // Reset Conway simulation when dimensions change.
    m_conwayReadIsA = true;
    m_conwayFrameCounter = 0;

    camera.recomputeAspectRatio(w, h);
}

void MyGL::assignSurfaceShaderUniforms() {
    selectedSurfaceShader->useProgram();

    if(selectedSurfaceShader->isUniformHandleValid("u_MVP")) {
        glm::mat4 mvp = camera.getViewProj();
        glContext.glUniformMatrix4fv(selectedSurfaceShader->getUniformHandle("u_MVP"),
                                     1,
                                     GL_FALSE,
                                     &mvp[0][0]);
        printGLErrorLog();
    }
    if(selectedSurfaceShader->isUniformHandleValid("u_View")) {
        glm::mat4 m = camera.getView();
        glContext.glUniformMatrix4fv(selectedSurfaceShader->getUniformHandle("u_View"),
                                     1,
                                     GL_FALSE,
                                     &m[0][0]);
        printGLErrorLog();
    }
    if(selectedSurfaceShader->isUniformHandleValid("u_Proj")) {
        glm::mat4 m = camera.getProj();
        glContext.glUniformMatrix4fv(selectedSurfaceShader->getUniformHandle("u_Proj"),
                                     1,
                                     GL_FALSE,
                                     &m[0][0]);
        printGLErrorLog();
    }
    // Pass the camera's forward vector to the current surface
    // shader if the shader uses it. For instance, we use
    // the camera's forward vector as the light direction
    // in the Lambert surface shader.
    if(selectedSurfaceShader->isUniformHandleValid("u_CamLook")) {
        selectedSurfaceShader->useProgram();
        GLuint handle = selectedSurfaceShader->getUniformHandle("u_CamLook");
        glContext.glUniform3f(handle,
                              camera.forward.x,
                              camera.forward.y,
                              camera.forward.z);
    }
    if(selectedSurfaceShader->isUniformHandleValid("u_CamPos")) {
        selectedSurfaceShader->useProgram();
        GLuint handle = selectedSurfaceShader->getUniformHandle("u_CamPos");
        glContext.glUniform3f(handle,
                              camera.eye.x,
                              camera.eye.y,
                              camera.eye.z);
    }

    if(selectedSurfaceShader->isUniformHandleValid("u_Time")) {
        glContext.glUniform1f(selectedSurfaceShader->getUniformHandle("u_Time"), currTime);
    }

    // Bind the Matcap texture if we're rendering the
    // Matcap shader, otherwise bind the model's texture
    if(selectedSurfaceShader == &progMatcap) {
        currentMatcapTex->bind(1);
        glContext.glUniform1i(selectedSurfaceShader->getUniformHandle("u_Texture"),
                              1);
    }
    else {
        meshTexture.bind(1);
        glContext.glUniform1i(selectedSurfaceShader->getUniformHandle("u_Texture"),
                              1);
    }
}

void MyGL::assignPostProcessShaderUniforms() {
    if(selectedPostProcessShader->isUniformHandleValid("u_Dimensions")) {
        selectedPostProcessShader->useProgram();
        GLuint handle = selectedPostProcessShader->getUniformHandle("u_Dimensions");
        glContext.glUniform2i(handle, width(), height());
    }
    if(selectedPostProcessShader->isUniformHandleValid("u_Time")) {
        selectedPostProcessShader->useProgram();
        glContext.glUniform1f(selectedPostProcessShader->getUniformHandle("u_Time"), currTime);
    }
}

void MyGL::render3dScene() {
    // Render into the post-process frame buffer instead of the window, so a
    // second pass can read the result as a texture. devicePixelRatio()
    // accounts for high-resolution displays.
    postProcessFrameBuffer.bindFrameBuffer();
    glContext.glViewport(0, 0,
                         width() * devicePixelRatio(),
                         height() * devicePixelRatio());

    // Clear the screen so that we only see newly drawn images
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Draw the background image as a screen-spanning quadrangle
    bgTexture.bind(2);
    progPostProcessNoOp.useProgram();
    glContext.glUniform1i(progPostProcessNoOp.getUniformHandle("u_Texture"),
                          2);
    progPostProcessNoOp.draw(quadDrawable);

    selectedSurfaceShader->draw(meshDrawable);

}

void MyGL::renderPostProcess() {
    // Send output back to the window. Qt widgets draw to their own default
    // frame buffer, so this isn't always 0.
    glContext.glBindFramebuffer(GL_FRAMEBUFFER, this->defaultFramebufferObject());
    glContext.glViewport(0, 0,
                         width() * devicePixelRatio(),
                         height() * devicePixelRatio());

    // Conway slot uses a persistent simulation with ping-pong framebuffers.
    if(selectedPostProcessShader == &progPostProcessConway) {
        // First frame seeds Conway from the current rendered scene.
        bool firstConwayFrame = (m_conwayFrameCounter == 0);
        // Any camera motion resets the simulation so it tracks the new view.
        bool cameraMoved = glm::length(camera.eye - m_prevCameraEye) > 0.0001f
                        || glm::length(camera.target - m_prevCameraTarget) > 0.0001f;
        m_prevCameraEye = camera.eye;
        m_prevCameraTarget = camera.target;

        if(cameraMoved) {
            m_conwayFrameCounter = 0;
        } else {
            ++m_conwayFrameCounter;
        }

        // Advance one generation per frame while the camera is still.
        int doStep = cameraMoved ? 0 : 1;
        int doReset = (cameraMoved || firstConwayFrame) ? 1 : 0;

        // Pick read/write roles for this frame, then swap after writing.
        FrameBuffer* readFB = m_conwayReadIsA ? &conwayFrameBufferA : &conwayFrameBufferB;
        FrameBuffer* writeFB = m_conwayReadIsA ? &conwayFrameBufferB : &conwayFrameBufferA;

        // On movement reset, or when a step is due, write a new state frame.
        if(doReset || doStep) {
            writeFB->bindFrameBuffer();
            glContext.glViewport(0, 0,
                                 width() * devicePixelRatio(),
                                 height() * devicePixelRatio());
            glClearColor(1.f, 1.f, 1.f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            postProcessFrameBuffer.bindToTextureSlot(0); // Current rendered scene
            readFB->bindToTextureSlot(1);               // Previous Conway state

            progPostProcessConway.useProgram();
            // Input scene texture used when resetting.
            if(progPostProcessConway.isUniformHandleValid("u_Texture")) {
                glContext.glUniform1i(progPostProcessConway.getUniformHandle("u_Texture"), 0);
            }
            // Previous Conway state texture used for neighbor lookup.
            if(progPostProcessConway.isUniformHandleValid("u_StateTex")) {
                glContext.glUniform1i(progPostProcessConway.getUniformHandle("u_StateTex"), 1);
            }
            // Reset flag: reseed cells from scene luminance threshold.
            if(progPostProcessConway.isUniformHandleValid("u_Reset")) {
                glContext.glUniform1i(progPostProcessConway.getUniformHandle("u_Reset"), doReset);
            }
            // Step flag: run one Conway generation when 1.
            if(progPostProcessConway.isUniformHandleValid("u_DoStep")) {
                glContext.glUniform1i(progPostProcessConway.getUniformHandle("u_DoStep"), doStep);
            }
            progPostProcessConway.draw(quadDrawable);

            m_conwayReadIsA = !m_conwayReadIsA;
            readFB = m_conwayReadIsA ? &conwayFrameBufferA : &conwayFrameBufferB;
        }

        // Present current Conway state to the default framebuffer.
        glContext.glBindFramebuffer(GL_FRAMEBUFFER, this->defaultFramebufferObject());
        glContext.glViewport(0, 0,
                             width() * devicePixelRatio(),
                             height() * devicePixelRatio());
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        readFB->bindToTextureSlot(0);
        progPostProcessNoOp.useProgram();
        glContext.glUniform1i(progPostProcessNoOp.getUniformHandle("u_Texture"), 0);
        progPostProcessNoOp.draw(quadDrawable);
    } else {
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        printGLErrorLog();
        // Place the texture that stores the image of the 3D render
        // into texture slot 0
        postProcessFrameBuffer.bindToTextureSlot(0);
        printGLErrorLog();

        // Set the sampler2D in the post-process shader to
        // read from the texture slot that we set the
        // texture into
        selectedPostProcessShader->useProgram();
        glContext.glUniform1i(selectedPostProcessShader->getUniformHandle("u_Texture"),
                              postProcessFrameBuffer.getTextureSlot());
        // draw quad with post shader
        selectedPostProcessShader->draw(quadDrawable);
    }
}

void MyGL::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    assignSurfaceShaderUniforms();
    assignPostProcessShaderUniforms();

    render3dScene();
    renderPostProcess();
}

void MyGL::mousePressEvent(QMouseEvent *e) {
    if(e->buttons() & (Qt::LeftButton | Qt::RightButton))
    {
        m_mousePosPrev = glm::vec2(e->pos().x(), e->pos().y());
    }
}

void MyGL::mouseMoveEvent(QMouseEvent *e) {
    glm::vec2 pos(e->pos().x(), e->pos().y());
    if(e->buttons() & Qt::LeftButton)
    {
        // Rotation
        glm::vec2 diff = 0.2f * (pos - m_mousePosPrev);
        m_mousePosPrev = pos;
        camera.RotateAboutGlobalUp(-diff.x);
        camera.RotateAboutLocalRight(-diff.y);
    }
    else if(e->buttons() & Qt::RightButton)
    {
        // Panning
        glm::vec2 diff = 0.05f * (pos - m_mousePosPrev);
        m_mousePosPrev = pos;
        camera.PanAlongRight(-diff.x);
        camera.PanAlongUp(diff.y);
    }
}

void MyGL::wheelEvent(QWheelEvent *e) {
    camera.Zoom(e->angleDelta().y() * 0.02f);
}

void MyGL::slot_ChangeSurfaceShader(int idx) {
    switch(idx) {
    case 0:
        selectedSurfaceShader = &progLambert;
        break;
    case 1:
        selectedSurfaceShader = &progBlinnPhong;
        break;
    case 2:
        selectedSurfaceShader = &progMatcap;
        break;
    case 3:
        selectedSurfaceShader = &progMelt;
        break;
    default:
        selectedSurfaceShader = &progLambert;
        break;
    }
}

void MyGL::slot_ChangePostShader(int idx) {
    switch(idx) {
    case 0:
        selectedPostProcessShader = &progPostProcessNoOp;
        break;
    case 1:
        selectedPostProcessShader = &progPostProcessSobel;
        break;
    case 2:
        selectedPostProcessShader = &progPostProcessBlur;
        break;
    case 3:
        selectedPostProcessShader = &progPostProcessRetro;
        break;
    case 4:
        // Switch to Conway mode and reseed on first frame.
        selectedPostProcessShader = &progPostProcessConway;
        m_conwayFrameCounter = 0;
        break;
    default:
        selectedPostProcessShader = &progPostProcessNoOp;
        break;
    }
}

void MyGL::slot_ChangeMatcap(int idx) {
    currentMatcapTex = matcapTextures[idx].get();
}

void MyGL::createMatcapTextures() {
    uPtr<Texture> t = mkU<Texture>(&glContext);
    currentMatcapTex = t.get();
    QString texturePath = ":/textures/red_wax.png";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));

    t = mkU<Texture>(&glContext);
    texturePath = ":/textures/silver.jpg";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));

    t = mkU<Texture>(&glContext);
    texturePath = ":/textures/plastic.png";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));

    t = mkU<Texture>(&glContext);
    texturePath = ":/textures/gold.png";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));

    t = mkU<Texture>(&glContext);
    texturePath = ":/textures/haunted.png";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));

    t = mkU<Texture>(&glContext);
    texturePath = ":/textures/normals.jpg";
    t->create(texturePath.toStdString().c_str());
    matcapTextures.push_back(std::move(t));
}
