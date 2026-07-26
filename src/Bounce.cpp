/*
 * Copyright (c) 2026 ThorVG project. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

#include "Example.h"

/**
 * Stores a two-dimensional value.
 */
struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;
};

/**
 * Defines the behavior shared by animated objects.
 */
struct Object
{
    Vec2 position;
    Vec2 velocity;

    /**
     * Advances the object by one frame.
     *
     * @param deltaSeconds Time elapsed since the previous frame, in seconds.
     * @param canvasSize Width and height of the drawable area.
     * @return True when the object collided with at least one boundary.
     */
    virtual bool update(float deltaSeconds, const Vec2& canvasSize) = 0;

    /**
     * Destroys the animated object.
     */
    virtual ~Object() = default;
};

/**
 * Represents a moving rectangular object.
 */
struct Rect : Object
{
    Vec2 size;

    /**
     * Moves the rectangle and resolves collisions against all four boundaries.
     *
     * @param deltaSeconds Time elapsed since the previous frame, in seconds.
     * @param canvasSize Width and height of the drawable area.
     * @return True when the rectangle collided with at least one boundary.
     */
    bool update(float deltaSeconds, const Vec2& canvasSize) override
    {
        position.x += velocity.x * deltaSeconds;
        position.y += velocity.y * deltaSeconds;

        bool collided = false;

        // Left boundary collision
        if (position.x < 0.0f) {
            position.x = 0.0f;
            velocity.x = std::abs(velocity.x);
            collided = true;
        }

        // Right boundary collision
        if (position.x + size.x > canvasSize.x) {
            position.x = std::max(0.0f, canvasSize.x - size.x);
            velocity.x = -std::abs(velocity.x);
            collided = true;
        }

        // Top boundary collision
        if (position.y < 0.0f) {
            position.y = 0.0f;
            velocity.y = std::abs(velocity.y);
            collided = true;
        }

        // Bottom boundary collision
        if (position.y + size.y > canvasSize.y) {
            position.y = std::max(0.0f, canvasSize.y - size.y);
            velocity.y = -std::abs(velocity.y);
            collided = true;
        }

        return collided;
    }
};

/**
 * Displays a named ThorVG logo inside a moving rectangle.
 */
struct Logo final : Rect
{
    std::string name;
    tvg::Scene* scene = nullptr;
    tvg::Shape* background = nullptr;

    /**
     * Creates a logo with its display name and initial motion properties.
     *
     * @param logoName Text displayed inside the logo.
     * @param initialPosition Initial top-left position of the logo.
     * @param initialVelocity Initial horizontal and vertical velocity.
     * @param logoSize Width and height of the logo.
     */
    explicit Logo(
        std::string logoName = "ThorVG",
        Vec2 initialPosition = {90.0f, 80.0f},
        Vec2 initialVelocity = {230.0f, 170.0f},
        Vec2 logoSize = {320.0f, 120.0f}
    ) : name(std::move(logoName))
    {
        position = initialPosition;
        velocity = initialVelocity;
        size = logoSize;
    }

    /**
     * Builds the ThorVG scene used to render the logo.
     *
     * @return True when every logo component was created successfully.
     */
    bool build()
    {
        scene = tvg::Scene::gen();
        background = tvg::Shape::gen();
        tvg::Text* text = tvg::Text::gen();
        if (!scene || !background || !text) return false;

        background->appendRect(0.0f, 0.0f, size.x, size.y, 22.0f, 22.0f);
        background->fill(35, 114, 200);
        background->strokeFill(255, 255, 255);
        background->strokeWidth(5.0f);
        scene->add(background);

        text->font("PublicSans-Regular");
        text->size(60.0f);
        text->text(name.c_str());
        text->fill(255, 255, 255);

        float textX = 0.0f;
        float textY = 0.0f;
        float textWidth = 0.0f;
        float textHeight = 0.0f;
        text->bounds(&textX, &textY, &textWidth, &textHeight);
        text->translate(
            (size.x - textWidth) * 0.5f - textX,
            (size.y - textHeight) * 0.5f - textY
        );
        scene->add(text);
        return true;
    }

    /**
     * Moves the complete logo scene to its current position.
     */
    void applyTransform()
    {
        scene->translate(position.x, position.y);
    }

    /**
     * Changes the logo color after a boundary collision.
     */
    void changeColor()
    {
        static uint32_t colorIndex = 0;
        static constexpr uint8_t colors[][3] = {
            {35, 114, 200},
            {133, 76, 191},
            {0, 153, 122},
            {225, 87, 89},
            {230, 145, 56}
        };
        constexpr uint32_t colorCount =
            static_cast<uint32_t>(sizeof(colors) / sizeof(colors[0]));

        colorIndex = (colorIndex + 1U) % colorCount;
        background->fill(
            colors[colorIndex][0],
            colors[colorIndex][1],
            colors[colorIndex][2]
        );
    }
};

/**
 * Runs the ThorVG bouncing-logo example.
 */
struct UserExample final : tvgexam::Example
{
    Logo logo;
    Vec2 canvasSize;
    uint32_t previousElapsed = 0;

    /**
     * Creates the background and the moving ThorVG logo.
     *
     * @param canvas Canvas receiving the example paints.
     * @param width Initial canvas width.
     * @param height Initial canvas height.
     * @return True when the example content was created successfully.
     */
    bool content(tvg::Canvas* canvas, uint32_t width, uint32_t height) override
    {
        if (!tvgexam::verify(tvg::Text::load(EXAMPLE_DIR"/font/PublicSans-Regular.ttf"))) return false;


        canvasSize = {
            static_cast<float>(width),
            static_cast<float>(height)
        };

        tvg::Shape* backdrop = tvg::Shape::gen();
        if (!backdrop || !logo.build()) return false;

        backdrop->appendRect(0.0f, 0.0f, canvasSize.x, canvasSize.y);
        backdrop->fill(8, 10, 15);
        canvas->add(backdrop);

        logo.applyTransform();
        canvas->add(logo.scene);
        return true;
    }

    /**
     * Advances the logo and requests a canvas update.
     *
     * @param canvas Canvas containing the logo.
     * @param elapsed Total elapsed time in milliseconds.
     * @return True when a new frame should be rendered.
     */
    bool update(tvg::Canvas* canvas, uint32_t elapsed) override
    {
        const uint32_t deltaMilliseconds = elapsed - previousElapsed;
        previousElapsed = elapsed;
        constexpr float maximumDeltaSeconds = 0.05f;
        const float deltaSeconds = std::min(
            static_cast<float>(deltaMilliseconds) * 0.001f,
            maximumDeltaSeconds
        );

        if (logo.update(deltaSeconds, canvasSize)) logo.changeColor();
        logo.applyTransform();
        return canvas->update() == tvg::Result::Success;
    }
};

/**
 * Starts the bouncing ThorVG logo example.
 *
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument values.
 * @return Process exit status.
 */
int main(int argc, char** argv)
{
    return tvgexam::main(new UserExample, argc, argv, true, 1024, 768, 4, true);
}
