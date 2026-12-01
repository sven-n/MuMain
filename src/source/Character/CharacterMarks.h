#pragma once

class CHARACTER;

// A place to show something with a character's parts (CSParts: the Game Master's sign, the siege teams' marks), for
// servers which mark more of their players, without editing the parts themselves.
namespace Engine::Characters
{
// Both members are optional. Neither is called for a character whose parts are not shown (cloaked).
struct MarkLayer
{
    // Creates, places and animates the mark; once per update, after the character's own parts.
    void (*update)(CHARACTER& character) = nullptr;
    // Draws it, after the character's own parts. Called while drawing: it must be cheap and change nothing.
    void (*render)(const CHARACTER& character) = nullptr;
};

// Layers are called in the order they were added. A layer must not add or remove layers while it is called. Returns
// the number to remove it with.
int AddMarkLayer(const MarkLayer& layer);
void RemoveMarkLayer(int id);

void UpdateMarks(CHARACTER& character);
void RenderMarks(const CHARACTER& character);
} // namespace Engine::Characters
