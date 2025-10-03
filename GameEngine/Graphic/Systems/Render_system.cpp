#include "Render_system.hpp"
#include "../../Registry/SparseArray.hpp"
#include "../Components/hpp/Transform.hpp"
#include "../Components/hpp/Drawable.hpp"
#include "../Components/hpp/Camera.hpp"
#include "../back_lib/IGraphicsBackend.hpp" 
#include "../../Registry/RegistryImpl.hpp"
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <iostream>

namespace sys {

static graphics::IGraphicsBackend* g_backend = nullptr;
static std::unordered_map<std::string, void*> g_textureCache;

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
        RenderItem(size_t i, int l) : index(i), layer(l) {}
    };
    
    std::vector<RenderItem> items;
    size_t minSize = std::min(transforms.size(), drawables.size());
    
    for (size_t i = 0; i < minSize; ++i) {
        if (!drawables.has(i) || !transforms.has(i))
            continue;
            
        auto* d = drawables.get_ptr(i);
        if (d && d->visible) {
            items.emplace_back(i, d->layer);
        }
    }
    
    std::sort(items.begin(), items.end(),
        [](const RenderItem& a, const RenderItem& b) {
            return a.layer < b.layer;
        });
    
    for (const auto& item : items) {
        auto* t = transforms.get_ptr(item.index);
        auto* d = drawables.get_ptr(item.index);
        
        if (!t || !d)
            continue;
        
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
        
        float renderX = t->_x;
        float renderY = t->_y;
        float renderScaleX = t->_scale_x;
        float renderScaleY = t->_scale_y;
        
        if (activeCamera) {
            renderX = (t->_x - activeCamera->x) * activeCamera->zoom;
            renderY = (t->_y - activeCamera->y) * activeCamera->zoom;
            renderScaleX *= activeCamera->zoom;
            renderScaleY *= activeCamera->zoom;
        }
        
        g_backend->drawSprite(
            texture,
            renderX, renderY,
            t->_rotation,
            renderScaleX, renderScaleY,
            d->tint,
            d->hasTextureRect ? &d->textureRect : nullptr
        );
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