#include "Render_system.hpp"
#include "../../Registry/SparseArray.hpp"
#include "../Components/hpp/Transform.hpp"
#include "../Components/hpp/Drawable.hpp"
#include "../Components/hpp/Text.hpp"
#include "../Components/hpp/Camera.hpp"
#include "../back_lib/IGraphicsBackend.hpp" 
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <iostream>

namespace sys {

static graphics::IGraphicsBackend* g_backend = nullptr;
static std::unordered_map<std::string, void*> g_textureCache;
static std::unordered_map<std::string, void*> g_fontCache;

void RenderSystem::render(registry& reg) {
    if (!g_backend) {
        std::cerr << "[RenderSystem] No backend set!" << std::endl;
        return;
    }
    
    if (!g_backend->isOpen()) {
        std::cerr << "[RenderSystem] Window is not open!" << std::endl;
        return;
    }
    
    g_backend->pollEvents();
    g_backend->clear(20, 20, 30);
    
    auto& transforms = reg.get_components<component::transform>();
    auto& drawables = reg.get_components<component::Drawable>();
    
    component::Camera* activeCamera = nullptr;
    try {
        auto& cameras = reg.get_components<component::Camera>();
        for (size_t i = 0; i < cameras.size(); ++i) {
            if (cameras.has(i)) {
                auto* cam = cameras.get_ptr(i);
                if (cam && cam->active) {
                    activeCamera = cam;
                    break;
                }
            }
        }
    } catch (...) {}
    
    struct RenderItem {
        size_t index;
        int layer;
        bool isText;
        RenderItem(size_t i, int l, bool text = false) : index(i), layer(l), isText(text) {}
    };
    
    std::vector<RenderItem> items;
    
    // Ajouter les drawables
    size_t minSize = std::min(transforms.size(), drawables.size());
    for (size_t i = 0; i < minSize; ++i) {
        if (!drawables.has(i) || !transforms.has(i))
            continue;
            
        auto* d = drawables.get_ptr(i);
        if (d && d->visible) {
            items.emplace_back(i, d->layer, false);
        }
    }
    
    // Ajouter les textes
    try {
        auto& texts = reg.get_components<component::Text>();
        for (size_t i = 0; i < texts.size(); ++i) {
            if (!texts.has(i) || !transforms.has(i))
                continue;
                
            auto* t = texts.get_ptr(i);
            if (t && t->visible) {
                items.emplace_back(i, t->layer, true);
            }
        }
    } catch (...) {
        std::cout << "[RenderSystem] No Text components registered" << std::endl;
    }
    
    // Trier par layer
    std::sort(items.begin(), items.end(),
        [](const RenderItem& a, const RenderItem& b) {
            return a.layer < b.layer;
        });
    
    // Rendu
    for (const auto& item : items) {
        auto* transform = transforms.get_ptr(item.index);
        if (!transform) continue;
        
        if (item.isText) {
            // Rendu de texte
            auto& texts = reg.get_components<component::Text>();
            auto* txt = texts.get_ptr(item.index);
            if (!txt) continue;
            
            // Charger la font si nécessaire
            void* font = nullptr;
            auto fontIt = g_fontCache.find(txt->fontPath);
            if (fontIt != g_fontCache.end()) {
                font = fontIt->second;
            } else {
                font = g_backend->loadFont(txt->fontPath, txt->fontSize);
                if (font) {
                    g_fontCache[txt->fontPath] = font;
                    std::cout << "[RenderSystem] Loaded font: " << txt->fontPath << " size: " << txt->fontSize << std::endl;
                } else {
                    std::cerr << "[RenderSystem] Failed to load font: " << txt->fontPath << std::endl;
                    continue;
                }
            }
            
            if (!font) continue;
            
            float renderX = transform->_x;
            float renderY = transform->_y;
            
            if (activeCamera) {
                renderX = (transform->_x - activeCamera->x) * activeCamera->zoom;
                renderY = (transform->_y - activeCamera->y) * activeCamera->zoom;
            }
            
            // Dessiner le texte (signature correcte selon IGraphicsBackend)
            g_backend->drawText(
                font,
                txt->content,
                renderX,
                renderY,
                txt->color,
                0.f,  // rotation
                1.f,  // scaleX
                1.f   // scaleY
            );
            
        } else {
            // Rendu de sprite (code existant)
            auto* d = drawables.get_ptr(item.index);
            if (!d) continue;
            
            void* texture = nullptr;
            auto it = g_textureCache.find(d->texturePath);
            if (it != g_textureCache.end()) {
                texture = it->second;
            } else {
                texture = g_backend->loadTexture(d->texturePath);
                if (texture) {
                    g_textureCache[d->texturePath] = texture;
                    std::cout << "[RenderSystem] Loaded texture: " << d->texturePath << std::endl;
                } else {
                    std::cerr << "[RenderSystem] Failed to load texture: " << d->texturePath << std::endl;
                }
            }
            
            if (!texture) continue;
            
            float renderX = transform->_x;
            float renderY = transform->_y;
            float renderScaleX = transform->_scale_x;
            float renderScaleY = transform->_scale_y;
            
            if (activeCamera) {
                renderX = (transform->_x - activeCamera->x) * activeCamera->zoom;
                renderY = (transform->_y - activeCamera->y) * activeCamera->zoom;
                renderScaleX *= activeCamera->zoom;
                renderScaleY *= activeCamera->zoom;
            }
            
            g_backend->drawSprite(
                texture,
                renderX, renderY,
                transform->_rotation,
                renderScaleX, renderScaleY,
                d->tint,
                d->hasTextureRect ? &d->textureRect : nullptr
            );
        }
    }
    
    g_backend->display();
}

} // namespace sys

extern "C" {
    void register_systems(registry& reg) {
        std::cout << "[RenderSystem] Registering render system..." << std::endl;
        
        reg.add_system([](registry& r) {
            static sys::RenderSystem renderSys;
            renderSys.render(r);
        });
        
        std::cout << "[RenderSystem] Render system registered successfully" << std::endl;
    }

    void set_graphics_backend(graphics::IGraphicsBackend* backend) {
        std::cout << "[RenderSystem] Setting backend: " << backend << std::endl;
        sys::g_backend = backend;
        std::cout << "[RenderSystem] Backend set successfully" << std::endl;
    }
}
