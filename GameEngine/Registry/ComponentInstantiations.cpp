#include "SparseArrayImpl.hpp"
#include "../Graphic/Components/hpp/Transform.hpp"
#include "../Graphic/Components/hpp/Drawable.hpp"
#include "../Graphic/Components/hpp/Controllable.hpp"
#include "../Graphic/Components/hpp/Camera.hpp"
#include "../Graphic/Components/hpp/Audio.hpp"
#include "../Graphic/Components/hpp/Text.hpp"
#include "../Graphic/Components/hpp/UIElement.hpp"

template class sparse_array<component::transform>;
template class sparse_array<component::Drawable>;
template class sparse_array<component::controllable>;
template class sparse_array<component::Camera>;
template class sparse_array<component::Audio>;
template class sparse_array<component::Text>;
template class sparse_array<component::UIElement>;
template class sparse_array<component::Button>;
template class sparse_array<component::Slider>;
template class sparse_array<component::Checkbox>;
template class sparse_array<component::TextBox>;