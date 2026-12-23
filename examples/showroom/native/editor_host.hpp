#pragma once
#include "../../pixelart/pixel_editor.hpp"
#include <SDL3/SDL.h>
#include <string>

namespace demo {
using Editor = amber8::PixelEditor;
using Edit = Editor::Command;

inline Edit editorKey(SDL_Keycode k,SDL_Keymod mods) {
    switch (k) {
    case SDLK_LEFT: return Edit::left;
    case SDLK_RIGHT: return Edit::right;
    case SDLK_UP: return Edit::up;
    case SDLK_DOWN: return Edit::down;
    case SDLK_TAB: return (mods & SDL_KMOD_SHIFT)?Edit::darker:Edit::lighter;
    case SDLK_SPACE: case SDLK_RETURN: return Edit::paint;
    case SDLK_X: case SDLK_BACKSPACE: return Edit::erase;
    case SDLK_U: return Edit::undo;
    case SDLK_N: return Edit::clear;
    case SDLK_R: return Edit::restore;
    case SDLK_S: return Edit::save;
    case SDLK_L: return Edit::load;
    case SDLK_H: return Edit::header;
    default: return Edit::none;
    }
}

inline const char* storeIcon(Editor& editor,Edit cmd,const std::string& directory,amber8::Color accent) {
    if (directory.empty()) return "Storage unavailable";
    auto path=directory+(cmd==Edit::header?"icon.hpp":"icon.a8");
    if (cmd==Edit::load) {
        Editor::Icon icon;
        SDL_IOStream* file=SDL_IOFromFile(path.c_str(),"rb");
        if (!file) return "Cannot open icon.a8";
        bool ok=SDL_GetIOSize(file)==Sint64(icon.data.size()) &&
                SDL_ReadIO(file,icon.data.data(),icon.data.size())==icon.data.size();
        if (!SDL_CloseIO(file) || !ok) return "Cannot read icon.a8";
        editor.replace(icon);
        return "Loaded icon.a8";
    }
    const auto& bytes=editor.sprite().data;
    std::string header;
    if (cmd==Edit::header) {
        const auto rgb=editor.sprite().expand(amber8::ramp(accent));
        header="#pragma once\n#include <amber8/sprite.hpp>\n"
               "inline constexpr amber8::Sprite<16,16,amber8::Mask::Binary> mySprite{{\n";
        for (unsigned i=0;i<rgb.data.size();++i)
            header+=std::to_string(rgb.data[i])+(i%16==15?",\n":",");
        header+="}};\n";
    }
    auto temp=path+".tmp";
    bool ok=cmd==Edit::header ? SDL_SaveFile(temp.c_str(),header.data(),header.size())
                              : SDL_SaveFile(temp.c_str(),bytes.data(),bytes.size());
    if (!ok || !SDL_RenamePath(temp.c_str(),path.c_str())) return "Save failed";
    SDL_Log("Saved %s",path.c_str());
    return cmd==Edit::header?"Exported icon.hpp":"Saved icon.a8";
}
}
