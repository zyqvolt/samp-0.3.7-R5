#include "game/modelfile.h"

#include <math.h>

// 0x000ba540
float __cdecl ModelVectorDot(const ModelVector* first, const ModelVector* second)
{
    return first->x * second->x + first->y * second->y + first->z * second->z;
}

// 0x000ba560
void __cdecl ModelVectorCross(ModelVector* out, const ModelVector* first, const ModelVector* second)
{
    out->x = (first->y * second->z) - (first->z * second->y);
    out->y = (first->z * second->x) - (first->x * second->z);
    out->z = (first->x * second->y) - (first->y * second->x);
}

// 0x000ba5a0
void __cdecl ModelVectorSubtract(ModelVector* out, const ModelVector* first, const ModelVector* second)
{
    out->x = first->x - second->x;
    out->y = first->y - second->y;
    out->z = first->z - second->z;
}

// 0x000ba5d0
void __cdecl ModelVectorAdd(ModelVector* out, const ModelVector* first, const ModelVector* second)
{
    out->x = first->x + second->x;
    out->y = first->y + second->y;
    out->z = first->z + second->z;
}

// 0x000ba600
float __cdecl ModelVectorLength(const ModelVector* vector)
{
    return (float)sqrt(vector->x * vector->x + vector->y * vector->y + vector->z * vector->z);
}

// 0x000ba630
void __cdecl ModelVectorNormalize(ModelVector* out, const ModelVector* vector)
{
    float scale = 1.0f / ModelVectorLength(vector);
    out->x = vector->x * scale;
    out->y = vector->y * scale;
    out->z = vector->z * scale;
}
