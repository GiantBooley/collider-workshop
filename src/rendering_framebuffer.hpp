#ifndef RENDERING_FRAMEBUFFER_HPP
#define RENDERING_FRAMEBUFFER_HPP

#include <glad/gl.h>

class RenderingFramebuffer {
public:
    RenderingFramebuffer(int width, int height);
    ~RenderingFramebuffer();

    GLuint getTexture() const;
    void resize(int width, int height);
    void bind();
    void unbind();
private:
    GLuint FBO, texture, RBO;
    int currentWidth;
    int currentHeight;
};

#endif //RENDERING_FRAMEBUFFER_HPP
