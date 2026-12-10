#define _CRT_SECURE_NO_WARNINGS

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <optional>
#include <random>
#include <vector>
#include <SFML/Audio.hpp>

// ------------------------------------------------------------
// 奶蛙粒子圣诞树 - SFML 3.1
// 把 f01.png 放在 exe 同一目录（通常是 x64/Release）
// 鼠标左键拖动旋转；滚轮缩放；松开后缓慢自动旋转。
// ------------------------------------------------------------

constexpr float PI = 3.14159265358979323846f;

struct Vec3 {
    float x{}, y{}, z{};
};

struct Particle {
    Vec3 p;
    sf::Color color;
    float size{};
};

struct Frog {
    Vec3 p;
    float scale{};
    float phase{};
};

struct Snow {
    Vec3 p;
    float speed{};
    float size{};
    float sway{};
};

struct Projected {
    sf::Vector2f pos;
    float scale{};
    float depth{};
};

std::mt19937 rng(std::random_device{}());

float randomFloat(float a, float b) {
    std::uniform_real_distribution<float> d(a, b);
    return d(rng);
}

int randomInt(int a, int b) {
    std::uniform_int_distribution<int> d(a, b);
    return d(rng);
}

sf::Color mixColor(const sf::Color& a, const sf::Color& b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return sf::Color(
        static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
        static_cast<std::uint8_t>(a.a + (b.a - a.a) * t)
    );
}

Vec3 rotateY(const Vec3& p, float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return { p.x * c + p.z * s, p.y, -p.x * s + p.z * c };
}

Projected project3D(const Vec3& point, float yaw, sf::Vector2u windowSize, float zoom) {
    const Vec3 r = rotateY(point, yaw);

    // 摄像机位于 z 正方向。数值越大，透视越明显。
    constexpr float cameraDistance = 900.0f;
    constexpr float focalLength = 1150.0f;

    // 以 1280x800 为设计基准，窗口变大时树也按比例变大；
    // 窗口变窄/变矮时则自动缩小，避免树超出屏幕。
    const float scaleX = static_cast<float>(windowSize.x) / 1280.0f;
    const float scaleY = static_cast<float>(windowSize.y) / 800.0f;
    const float adaptiveScale = std::clamp(std::min(scaleX, scaleY), 0.45f, 2.6f);

    const float depth = cameraDistance - r.z;
    const float perspective =
        focalLength / std::max(100.0f, depth) * zoom * adaptiveScale;

    const float centerX = static_cast<float>(windowSize.x) * 0.5f;
    const float centerY = static_cast<float>(windowSize.y) * 0.50f;

    return {
        { centerX + r.x * perspective, centerY - r.y * perspective },
        perspective,
        r.z
    };
}

void addGlow(sf::RenderWindow& window, sf::Vector2f pos, float radius,
    sf::Color color, std::uint8_t alpha = 45) {

    // 最外层：大范围、低透明度，柔和扩散
    sf::CircleShape outer(radius * 4.5f, 64);
    outer.setOrigin({ radius * 4.5f, radius * 4.5f });
    outer.setPosition(pos);
    outer.setFillColor(sf::Color(color.r, color.g, color.b, alpha / 12));

    // 中间层：柔和光晕
    sf::CircleShape middle(radius * 2.8f, 64);
    middle.setOrigin({ radius * 2.8f, radius * 2.8f });
    middle.setPosition(pos);
    middle.setFillColor(sf::Color(color.r, color.g, color.b, alpha / 5));

    // 内层：集中光线
    sf::CircleShape inner(radius * 1.5f, 48);
    inner.setOrigin({ radius * 1.5f, radius * 1.5f });
    inner.setPosition(pos);
    inner.setFillColor(sf::Color(color.r, color.g, color.b, alpha / 3));

    // 中心光点
    sf::CircleShape core(radius * 0.65f, 32);
    core.setOrigin({ radius * 0.65f, radius * 0.65f });
    core.setPosition(pos);
    core.setFillColor(sf::Color(255, 247, 218, 230));

    window.draw(outer);
    window.draw(middle);
    window.draw(inner);
    window.draw(core);
}

void makeStar(sf::RenderWindow& window, sf::Vector2f center, float radius, float rotation) {
    addGlow(window, center, radius * 0.85f, sf::Color(255, 211, 112), 100);

    sf::ConvexShape star(10);
    for (int i = 0; i < 10; ++i) {
        const float a = rotation - PI / 2.0f + i * PI / 5.0f;
        const float r = (i % 2 == 0) ? radius : radius * 0.43f;
        star.setPoint(static_cast<std::size_t>(i),
            { std::cos(a) * r, std::sin(a) * r });
    }
    star.setFillColor(sf::Color(255, 226, 151));
    star.setOutlineThickness(1.0f);
    star.setOutlineColor(sf::Color(255, 247, 218, 210));
    star.setPosition(center);
    window.draw(star);
}

int main() {
    sf::RenderWindow window(sf::VideoMode({ 1280u, 800u }), "Milk Frog - Particle Christmas Tree");

    // 背景音乐
    sf::Music backgroundMusic;

    if (!backgroundMusic.openFromFile("background.mp3")) {
        std::cerr << "无法加载背景音乐 background.mp3！\n";
    }
    else {
        backgroundMusic.setLooping(true);  // 循环播放
        backgroundMusic.setVolume(35.0f);  // 音量：0~100
        backgroundMusic.play();            // 开始播放
    }

    window.setFramerateLimit(60);
    window.setVerticalSyncEnabled(true);

    sf::Texture frogTexture;
    if (!frogTexture.loadFromFile("f01.png")) {
        std::cerr << "无法加载 f01.png！\n"
            << "请把 f01.png 放到 Project1.exe 所在的文件夹中。\n";
        return 1;
    }

    const sf::Vector2u texSize = frogTexture.getSize();
    std::cout << "奶蛙图片加载成功: " << texSize.x << " x " << texSize.y << '\n';

    // 树体粒子：圆锥形分布 + 螺旋光带，形成有空间厚度的粒子树。
    std::vector<Particle> treeParticles;
    treeParticles.reserve(6200);

    const sf::Color deepGreen(12, 125, 62);
    const sf::Color mintGreen(90, 255, 165);
    const sf::Color gold(255, 196, 91);
    const sf::Color red(255, 87, 105);

    constexpr int TREE_COUNT = 5200;
    for (int i = 0; i < TREE_COUNT; ++i) {
        const float t = randomFloat(0.015f, 0.99f); // 从树底到树尖
        const float maxRadius = 220.0f * std::pow(1.0f - t, 0.88f);
        const float radius = maxRadius * std::sqrt(randomFloat(0.06f, 1.0f));
        const float angle = randomFloat(0.0f, 2.0f * PI);

        Vec3 p{
            std::cos(angle) * radius,
            -255.0f + t * 510.0f,
            std::sin(angle) * radius * 0.78f
        };

        sf::Color c = mixColor(deepGreen, mintGreen, randomFloat(0.08f, 0.85f));
        const int accent = randomInt(0, 100);
        if (accent < 7) c = mixColor(gold, sf::Color(255, 245, 190), randomFloat(0.0f, 0.45f));
        else if (accent < 10) c = red;

        c.a = static_cast<std::uint8_t>(randomInt(125, 235));
        treeParticles.push_back({ p, c, randomFloat(1.0f, 2.5f) });
    }

    // 螺旋粒子光带：让树体有更明显的流动感。
    // 更明显的螺旋粒子光带
    for (int i = 0; i < 2200; ++i) {
        const float t = static_cast<float>(i) / 2199.0f;
        const float angle = t * PI * 16.0f;
        const float radius = 235.0f * (1.0f - t) * 0.98f;
        Vec3 p{
            std::cos(angle) * radius,
            -250.0f + t * 500.0f,
            std::sin(angle) * radius * 0.78f
        };
        sf::Color c;

        if (i % 12 == 0) {
            c = sf::Color(255, 218, 125, 255);  // 金色亮点
        }
        else if (i % 5 == 0) {
            c = sf::Color(130, 255, 190, 255);  // 明亮薄荷绿
        }
        else {
            c = sf::Color(65, 245, 145, 240);   // 鲜艳绿色
        }

        treeParticles.push_back({ p, c, randomFloat(1.8f, 3.2f) });
    }

    // 奶蛙挂件：放在树体外侧，不让奶蛙本身组成整棵树。
    std::vector<Frog> frogs;
    constexpr int FROG_COUNT = 19;
    for (int i = 0; i < FROG_COUNT; ++i) {
        const float t = 0.13f + (static_cast<float>(i) / FROG_COUNT) * 0.78f
            + randomFloat(-0.025f, 0.025f);
        const float angle = i * 2.399963f + randomFloat(-0.25f, 0.25f);
        const float radius = 220.0f * std::pow(1.0f - t, 0.88f) * 1.10f;
        frogs.push_back({
            { std::cos(angle) * radius, -255.0f + t * 510.0f,
              std::sin(angle) * radius * 0.83f },
            randomFloat(0.032f, 0.044f),
            randomFloat(0.0f, 2.0f * PI)
            });
    }

    // 彩灯沿着树体螺旋分布。
    std::vector<Vec3> lights;
    std::vector<sf::Color> lightColors;
    const sf::Color palette[] = {
        sf::Color(255, 205, 105), sf::Color(255, 95, 112),
        sf::Color(104, 224, 255), sf::Color(255, 244, 190)
    };
    for (int i = 0; i < 48; ++i) {
        const float t = 0.06f + static_cast<float>(i) / 48.0f * 0.88f;
        const float angle = t * PI * 12.0f;
        const float radius = 220.0f * std::pow(1.0f - t, 0.88f) * 1.02f;
        lights.push_back({
            std::cos(angle) * radius,
            -255.0f + t * 510.0f,
            std::sin(angle) * radius * 0.82f
            });
        lightColors.push_back(palette[i % 4]);
    }

    // 3D 雪花。
    std::vector<Snow> snow;
    for (int i = 0; i < 180; ++i) {
        snow.push_back({
            { randomFloat(-520.0f, 520.0f), randomFloat(-390.0f, 410.0f),
              randomFloat(-320.0f, 320.0f) },
            randomFloat(22.0f, 75.0f),
            randomFloat(1.0f, 3.0f),
            randomFloat(0.5f, 2.2f)
            });
    }

    float yaw = 0.0f;
    float zoom = 1.0f;
    bool dragging = false;
    sf::Vector2i lastMouse{};

    sf::Clock clock;
    float elapsed = 0.0f;

    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.04f);
        elapsed += dt;

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                // 重设视图，使绘制坐标始终与当前窗口像素尺寸一致。
                // 否则窗口最大化/全屏后，旧视图可能造成画面偏移或被裁切。
                const float w = static_cast<float>(std::max(1u, resized->size.x));
                const float h = static_cast<float>(std::max(1u, resized->size.y));
                sf::View view(sf::FloatRect({ 0.0f, 0.0f }, { w, h }));
                window.setView(view);
            }
            else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (pressed->button == sf::Mouse::Button::Left) {
                    dragging = true;
                    lastMouse = pressed->position;
                }
            }
            else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (released->button == sf::Mouse::Button::Left) dragging = false;
            }
            else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                if (dragging) {
                    const int dx = moved->position.x - lastMouse.x;
                    yaw += static_cast<float>(dx) * 0.008f;
                    lastMouse = moved->position;
                }
            }
            else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                zoom *= (wheel->delta > 0) ? 1.10f : 0.91f;
                zoom = std::clamp(zoom, 0.65f, 1.55f);
            }
            else if (event->is<sf::Event::KeyPressed>()) {
                const auto* key = event->getIf<sf::Event::KeyPressed>();
                if (key && key->code == sf::Keyboard::Key::Escape) window.close();
                if (key && key->code == sf::Keyboard::Key::Left) yaw -= 0.10f;
                if (key && key->code == sf::Keyboard::Key::Right) yaw += 0.10f;
            }
        }

        // 没有拖动时自动慢速旋转。
        if (!dragging) yaw += dt * 0.18f;

        // 更新雪花位置。
        for (auto& flake : snow) {
            flake.p.y -= flake.speed * dt;
            flake.p.x += std::sin(elapsed * flake.sway + flake.p.z * 0.01f) * 12.0f * dt;
            if (flake.p.y < -430.0f) {
                flake.p.y = 430.0f;
                flake.p.x = randomFloat(-520.0f, 520.0f);
                flake.p.z = randomFloat(-320.0f, 320.0f);
            }
        }

        window.clear(sf::Color(4, 8, 16));

        // 背景远处微弱星尘。
        for (int i = 0; i < 95; ++i) {
            const float x = std::fmod(i * 137.0f + 23.0f, static_cast<float>(window.getSize().x));
            const float y = std::fmod(i * 83.0f + 17.0f, static_cast<float>(window.getSize().y));
            const float pulse = 0.5f + 0.5f * std::sin(elapsed * 1.2f + i);
            sf::CircleShape dot(0.8f + pulse * 0.7f);
            dot.setPosition({ x, y });
            dot.setFillColor(sf::Color(135, 170, 190,
                static_cast<std::uint8_t>(35 + pulse * 70)));
            window.draw(dot);
        }

        // 先绘制树体粒子。使用 SFML 点图元，避免数千次 draw 调用。
        std::vector<sf::Vertex> vertices;
        vertices.reserve(treeParticles.size());
        for (const auto& particle : treeParticles) {
            const Projected pr = project3D(particle.p, yaw, window.getSize(), zoom);
            sf::Color c = particle.color;
            const float twinkle = 0.82f + 0.18f * std::sin(elapsed * 2.0f + particle.p.x * 0.04f);
            c.r = static_cast<std::uint8_t>(std::clamp(c.r * twinkle, 0.0f, 255.0f));
            c.g = static_cast<std::uint8_t>(std::clamp(c.g * twinkle, 0.0f, 255.0f));
            c.b = static_cast<std::uint8_t>(std::clamp(c.b * twinkle, 0.0f, 255.0f));
            vertices.emplace_back(pr.pos, c);
        }
        window.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Points);

        // 画一圈柔和光点，让螺旋带更有发光感。
        for (int i = 0; i < 70; ++i) {
            const float t = static_cast<float>(i) / 70.0f;
            const float a = t * PI * 13.0f + elapsed * 0.12f;
            const float r = 223.0f * (1.0f - t) * 0.98f;
            Vec3 p{ std::cos(a) * r, -250.0f + t * 500.0f, std::sin(a) * r * 0.8f };
            const auto pr = project3D(p, yaw, window.getSize(), zoom);
            addGlow(window, pr.pos, std::max(1.4f, 2.2f * pr.scale), sf::Color(95, 255, 174), 34);
        }

        // 彩灯闪烁。
        for (std::size_t i = 0; i < lights.size(); ++i) {
            const auto pr = project3D(lights[i], yaw, window.getSize(), zoom);
            const float pulse = 0.55f + 0.45f * std::sin(elapsed * 3.0f + static_cast<float>(i) * 1.7f);
            const float radius = (2.2f + pulse * 1.8f) * pr.scale;
            addGlow(window, pr.pos, radius, lightColors[i],
                static_cast<std::uint8_t>(45 + pulse * 65));
        }

        // 树顶星星。
        const auto star = project3D({ 0.0f, 280.0f, 0.0f }, yaw, window.getSize(), zoom);
        makeStar(window, star.pos, 19.0f * star.scale, elapsed * 0.12f);

        // 奶蛙挂件按深度从远到近绘制。
        struct FrogDraw {
            Projected pr;
            const Frog* frog;
        };
        std::vector<FrogDraw> frogDraws;
        for (const auto& frog : frogs) {
            frogDraws.push_back({ project3D(frog.p, yaw, window.getSize(), zoom), &frog });
        }
        std::sort(frogDraws.begin(), frogDraws.end(),
            [](const FrogDraw& a, const FrogDraw& b) {
                return a.pr.depth < b.pr.depth;
            });

        for (const auto& item : frogDraws) {
            const Frog& frog = *item.frog;
            sf::Sprite sprite(frogTexture);
            sprite.setOrigin({ texSize.x * 0.5f, texSize.y * 0.5f });
            const float s = frog.scale * item.pr.scale;
            sprite.setScale({ s, s });
            sprite.setPosition(item.pr.pos);
            // 轻微摆动，让挂件看起来像悬挂在树上。
            sprite.setRotation(sf::degrees(std::sin(elapsed * 1.5f + frog.phase) * 3.5f));
            window.draw(sprite);

            // 挂件附近的小金色挂钩光点。
            addGlow(window, { item.pr.pos.x, item.pr.pos.y - 25.0f * item.pr.scale },
                1.5f, sf::Color(255, 205, 116), 24);
        }

        // 近处雪花最后绘制，增强空间层次。
        for (const auto& flake : snow) {
            const auto pr = project3D(flake.p, yaw * 0.15f, window.getSize(), zoom);
            const float r = std::max(0.7f, flake.size * pr.scale);
            sf::CircleShape snowDot(r, 8);
            snowDot.setOrigin({ r, r });
            snowDot.setPosition(pr.pos);
            snowDot.setFillColor(sf::Color(220, 239, 255,
                static_cast<std::uint8_t>(100 + std::min(120.0f, pr.scale * 100.0f))));
            window.draw(snowDot);
        }

        // 画面边缘暗角：用透明深色边框弱化视觉干扰。
        const auto size = window.getSize();
        sf::RectangleShape topShade({ static_cast<float>(size.x), 22.0f });
        topShade.setFillColor(sf::Color(0, 0, 0, 45));
        window.draw(topShade);
        sf::RectangleShape bottomShade({ static_cast<float>(size.x), 28.0f });
        bottomShade.setPosition({ 0.0f, static_cast<float>(size.y) - 28.0f });
        bottomShade.setFillColor(sf::Color(0, 0, 0, 55));
        window.draw(bottomShade);

        window.display();
    }

    return 0;
}

