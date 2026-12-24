#pragma once
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QString>
#include <unordered_map>
#include <QMouseEvent>
#include "shaderprogram.h"
#include "drawables.h"
#include "framebuffer.h"
#include "camera.h"
#include <QTimer>

class MyGL : public QOpenGLWidget
{
    Q_OBJECT

private:
    // In order for multiple different classes to have
    // access to the OpenGL API using Qt's QOpenGLFunctions
    // class, we need to make an instance of QOpenGLFunctions
    // and pass a pointer to it to every object that needs it.
    // So, MyGL holds the object and passes it to every
    // ShaderProgram and Drawable.
    QOpenGLFunctions_3_3_Core glContext;

    // A timer that is set up to fire every 16 milliseconds,
    // and causes MyGL::tick() to be called each time.
    // You can use tick() to update your shader's time variable
    // if you want to animate anything.
    QTimer timer;
    float currTime;

    // A handle for our Vertex Array Object.
    // This will store the Vertex Buffer Objects
    // that we use to represent our geometry data.
    GLuint vao;

    /// Surface shaders
    // Applies the Lambertian reflection model to
    // the drawn mesh
    ShaderProgram progLambert;
    // Applies the Blinn-Phong reflection model to
    // the drawn mesh
    ShaderProgram progBlinnPhong;
    // Applies the matcap / lit sphere reflection
    // model to the drawn mesh
    ShaderProgram progMatcap;
    // Melts the mesh into a puddle and back, with rainbow coloring
    ShaderProgram progMelt;

    /// Post-process shaders
    // A shader for performing the post-process render pass
    // with the Quad geometry. Just renders the texture
    // with no alterations.
    ShaderProgram progPostProcessNoOp;
    // Applies a Sobel edge-detection filter to
    // the image
    ShaderProgram progPostProcessSobel;
    // Applies a Gaussian blur to the image
    ShaderProgram progPostProcessBlur;
    // Pixelates the image, with scanlines and a reduced palette
    ShaderProgram progPostProcessRetro;
    // Conway post-process effect
    ShaderProgram progPostProcessConway;

    // Pointers to the shaders currently chosen in the
    // shader controls GUI.
    ShaderProgram *selectedSurfaceShader,
                  *selectedPostProcessShader;

    Mesh meshDrawable;
    Quad quadDrawable;

    FrameBuffer postProcessFrameBuffer;
    // Conway simulation ping-pong buffers + state
    FrameBuffer conwayFrameBufferA;
    FrameBuffer conwayFrameBufferB;
    bool m_conwayReadIsA;
    glm::vec3 m_prevCameraEye;
    glm::vec3 m_prevCameraTarget;
    int m_conwayFrameCounter;

    Texture meshTexture;
    Texture bgTexture;
    std::vector<uPtr<Texture>> matcapTextures;
    Texture *currentMatcapTex;
    void createMatcapTextures();

    Camera camera;
    // A variable used to track the mouse's previous position when
    // clicking and dragging on the GL viewport. Used to move the camera
    // in the scene.
    glm::vec2 m_mousePosPrev;

    // Called from render3dScene(). Passes the appropriate
    // values into the uniform variables read by the currently
    // selected surface shader program.
    void assignSurfaceShaderUniforms();
    void assignPostProcessShaderUniforms();
    // Draws the background and the Mesh into the post-process frame buffer.
    void render3dScene();
    // Draws a screen-sized Quad that applies the selected post-process shader
    // to the image made by render3dScene().
    void renderPostProcess();

public:
    MyGL(QWidget *parent);
    ~MyGL();

    /// The following three functions are automatically called
    /// by QOpenGLWidget (MyGL's parent class)

    // Use this function to initialize all of your OpenGL
    // components, like your shader program(s), vertex buffers,
    // shader variable handles, etc.
    // Called automatically by QOpenGLWidget one time only,
    // just after MyGL is constructed.
    void initializeGL() override;
    // Use this function to pass any window size information to
    // your shaders.
    // Called automatically whenever the OpenGL window is resized,
    // including when MyGL is first initialized then sized up to the
    // dimensions set for it in the UI editor.
    void resizeGL(int w, int h) override;
    // Make all of your draw calls in this function; doing them
    // anywhere else won't work. Called *once* automatically
    // by MyGL's initialization, then you have to manually call it
    // using QOpenGLWidget's update() function. DO NOT CALL paintGL()
    // directly! Only call it by calling update()!
    void paintGL() override;

    /// The following function is automatically called whenever Qt detects
    /// a mouse movement. We will use it to pass out cursor's current location
    /// to our shader.
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;

    /// The functions below are useful for determining what's going wrong
    /// with your OpenGL code

    // Prints out the highest version of OpenGL supported by your hardware
    void debugContextVersion();

public slots:
    void slot_ChangeSurfaceShader(int);
    void slot_ChangePostShader(int);
    void slot_ChangeMatcap(int);
    void tick();
};
