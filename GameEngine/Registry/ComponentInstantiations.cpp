#include "SparseArrayImpl.hpp"
#include "../Graphic/Components/hpp/Transform.hpp"
#include "../Graphic/Components/hpp/Drawable.hpp"
#include "../Graphic/Components/hpp/Controllable.hpp"
#include "../Graphic/Components/hpp/Camera.hpp"

template class sparse_array<component::transform>;
template class sparse_array<component::Drawable>;
template class sparse_array<component::controllable>;
template class sparse_array<component::Camera>;
