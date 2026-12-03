#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <sstream>
#include <string>

namespace util {

    // Used when degrees are concerned
    constexpr float PI = 3.14159265358979f;

    // Length of a vector (Pythagoras): how far is this point from (0,0)?
    inline float length(sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    // Same direction, but length 1 for directional pointing
    inline sf::Vector2f normalised(sf::Vector2f v) {
        const float l = length(v);
        if (l <= 0.0001f) return sf::Vector2f(0.f, -1.f);
        return sf::Vector2f(v.x / l, v.y / l);
    }

    //Linear interpolation: t = 0 gives a, t = 1 gives b, t = 0.5 gives halfway between.
    inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

    //The same, for points (does x and y separately).
    inline sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) {
        return sf::Vector2f(lerp(a.x, b.x, t), lerp(a.y, b.y, t));
    }

    // Keeps a number between lo and hi.
    inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

    //draw a long thin rectangle and rotate it.as SFML does not have an option for a thick line
    inline void drawThickLine(sf::RenderTarget& target, sf::Vector2f p0, sf::Vector2f p1,
        float thickness, sf::Color colour) {
        const sf::Vector2f d = p1 - p0;
        const float len = length(d);
        sf::RectangleShape rect(sf::Vector2f(len + 0.5f, thickness));
        rect.setOrigin(0.f, thickness * 0.5f); // pivot on the left-middle so it rotates around p0
        rect.setPosition(p0);
        rect.setRotation(std::atan2(d.y, d.x) * 180.f / PI); // atan2 gives radians, SFML wants degrees hence *180/PI
        rect.setFillColor(colour);
        target.draw(rect);
    }

    // Builds an ellipse out of straight segments. More points = smoother.
    inline sf::ConvexShape makeEllipse(sf::Vector2f centre, sf::Vector2f radii, std::size_t points = 64) {
        sf::ConvexShape shape(points);
        for (std::size_t i = 0; i < points; ++i) {
            const float a = 2.f * PI * static_cast<float>(i) / static_cast<float>(points);
            shape.setPoint(i, sf::Vector2f(centre.x + std::cos(a) * radii.x,
                centre.y + std::sin(a) * radii.y));
        }
        return shape;
    }

    // Breaks text onto several lines
    inline std::string wrapText(const std::string& text, std::size_t width) {
        std::istringstream words(text); // lets us read the text one word at a time
        std::string word;
        std::string out;
        std::size_t lineLen = 0;
        while (words >> word) {
            if (lineLen > 0 && lineLen + 1 + word.size() > width) {
                out += '\n'; // the next word won't fit: start a new line
                lineLen = 0;
            }
            else if (lineLen > 0) {
                out += ' '; // otherwise just put a space between words
                ++lineLen;
            }
            out += word;
            lineLen += word.size();
        }
        return out;
    }

    // Draws a fish at the origin of whatever transform is in `states`.
    // So the caller positions / rotates / scales the fish by setting up the transform first.
    inline void drawFishBody(sf::RenderTarget& target, const sf::RenderStates& states,
        sf::Color body, sf::Color tail, sf::Color outline) {
        sf::ConvexShape bodyShape = makeEllipse(sf::Vector2f(0.f, 0.f), sf::Vector2f(17.f, 8.f), 20);
        bodyShape.setFillColor(body);
        bodyShape.setOutlineColor(outline);
        bodyShape.setOutlineThickness(1.f);
        target.draw(bodyShape, states);

        sf::ConvexShape tailShape(3); // a triangle
        tailShape.setPoint(0, sf::Vector2f(-14.f, 0.f));
        tailShape.setPoint(1, sf::Vector2f(-28.f, -9.f));
        tailShape.setPoint(2, sf::Vector2f(-28.f, 9.f));
        tailShape.setFillColor(tail);
        target.draw(tailShape, states);

        sf::CircleShape eye(1.8f);
        eye.setOrigin(1.8f, 1.8f); // origin at the centre so position = centre of the eye
        eye.setPosition(10.f, -2.f);
        eye.setFillColor(sf::Color::Black);
        target.draw(eye, states);
    }

} // namespace util