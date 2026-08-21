#pragma once
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>
#include <vector>
#include "../libs/effect_engine/effect_engine_c.h"

using namespace godot;

// Recurse a recipe-tree node (non-owning view) into a nested Dictionary.
static Dictionary ee_node_to_dict(const EERecipeNode *n) {
    Dictionary d;
    int kind = effect_engine_node_kind(n);
    if(kind < 0) return d;
    d["kind"] = kind;                                   // 0 source / 1 mix / 2 alter / 3 subtract
    d["id"]   = String(effect_engine_node_id(n));
    PackedInt32Array dims;
    int m = effect_engine_node_domain_count(n) * 3;
    dims.resize(m);
    effect_engine_node_dimensions(n, dims.ptrw(), m);
    d["dimensions"] = dims;
    if (kind == 0) {                                    // SOURCE
        d["tier"] = String(effect_engine_node_tier(n));
    } else {                                            // MIX / ALTER
        d["operation_id"] = String(effect_engine_node_operation_id(n));
        if (kind == 1 || kind == 3) d["time"] = effect_engine_node_time(n);
        if (kind == 2) d["alter_object_id"] = String(effect_engine_node_alter_object_id(n));
        Array children;
        int c = effect_engine_node_child_count(n);
        for (int i = 0; i < c; ++i)
            children.push_back(ee_node_to_dict(effect_engine_node_child(n, i)));
        d["children"] = children;
    }
    return d;
}

// An ingredient (source or mysterious object).
class EEIngredientRef : public RefCounted {
    GDCLASS(EEIngredientRef, RefCounted)
public:
    EEIngredient *handle = nullptr;
    ~EEIngredientRef() { if (handle) effect_engine_ingredient_free(handle); } // Rule 1: freed for you

    // The raw coordinates, as a flat array [d0x,d0y,d0z, d1x,d1y,d1z, ...].
    PackedInt32Array get_dimensions() const {
        PackedInt32Array out;
        int n = effect_engine_ingredient_domain_count(handle) * 3;
        out.resize(n);
        effect_engine_ingredient_dimensions(handle, out.ptrw(), n);
        return out;
    }
    // Nested Dictionary of the binary recipe tree that made this ingredient.
    Dictionary get_recipe_tree() const {
        return ee_node_to_dict(effect_engine_ingredient_root(handle));
    }
protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("get_dimensions"), &EEIngredientRef::get_dimensions);
        ClassDB::bind_method(D_METHOD("get_recipe_tree"), &EEIngredientRef::get_recipe_tree);
    }
};

// A craft result.
class EECraftedRef : public RefCounted {
    GDCLASS(EECraftedRef, RefCounted)
public:
    EECrafted *handle = nullptr;
    ~EECraftedRef() { if (handle) effect_engine_crafted_free(handle); }

    String get_effect_id() const {                       // "" means null effect (Rule 5)
        return String(effect_engine_crafted_effect_id(handle));
    }
    Dictionary get_active_domains() const {              // { domain_name: distance }
        Dictionary d;
        int n = effect_engine_crafted_active_domain_count(handle);
        for (int i = 0; i < n; ++i)
            d[String(effect_engine_crafted_active_domain_id(handle, i))] =
                effect_engine_crafted_active_domain_distance(handle, i);
        return d;
    }
    Dictionary get_recipe_tree() const {
        return ee_node_to_dict(effect_engine_crafted_root(handle));
    }
protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("get_effect_id"), &EECraftedRef::get_effect_id);
        ClassDB::bind_method(D_METHOD("get_active_domains"), &EECraftedRef::get_active_domains);
        ClassDB::bind_method(D_METHOD("get_recipe_tree"), &EECraftedRef::get_recipe_tree);
    }
};

// The engine.
class EffectEngineGD : public RefCounted {
    GDCLASS(EffectEngineGD, RefCounted)
    EffectEngine *engine = nullptr;
public:
    ~EffectEngineGD() { if (engine) effect_engine_destroy(engine); }

    bool load(const String &path) {
        engine = effect_engine_load(path.utf8().get_data());
        return engine != nullptr;                        // false → call last_error()
    }
    String last_error() const { return String(effect_engine_last_error()); }

    Ref<EEIngredientRef> get_source(const String &id, const String &tier) {
        EEIngredient *h = effect_engine_get_source(engine, id.utf8().get_data(),
                                                   tier.utf8().get_data());
        if (!h) return Ref<EEIngredientRef>();           // null → check last_error()
        Ref<EEIngredientRef> r; r.instantiate(); r->handle = h;
        return r;
    }
    Ref<EEIngredientRef> mix(const TypedArray<EEIngredientRef> &ingredients,
                             const String &op, int brew_time) {
        std::vector<const EEIngredient *> handles;
        handles.reserve(ingredients.size());
        for (int i = 0; i < ingredients.size(); i++){
            Ref<EEIngredientRef> ing = ingredients[i];
            if(ing.is_null()) return Ref<EEIngredientRef>();
            handles.push_back(ing->handle);
        }
        EEIngredient *h = effect_engine_mix(engine, handles.data(), handles.size(),
                                            op.utf8().get_data(), brew_time);
        if (!h) return Ref<EEIngredientRef>();
        Ref<EEIngredientRef> r; r.instantiate(); r->handle = h;
        return r;
    }

    Ref<EEIngredientRef> subtract(const Ref<EEIngredientRef> &base, const Ref<EEIngredientRef> &subtractor,  int time){
        EEIngredient *h = effect_engine_subtract(engine, base->handle, subtractor->handle, time);
        if(!h) return Ref<EEIngredientRef>();
        Ref<EEIngredientRef> r; r.instantiate(); r->handle = h;
        return r;
    }
    // Transform one object with a named "alter object" from your JSON config.
    Ref<EEIngredientRef> alter(const Ref<EEIngredientRef> &target, const String &alter_id) {
        EEIngredient *h = effect_engine_alter(engine, target->handle,
                                              alter_id.utf8().get_data());
        if (!h) return Ref<EEIngredientRef>();           // null → check last_error()
        Ref<EEIngredientRef> r; r.instantiate(); r->handle = h;
        return r;
    }
    Ref<EECraftedRef> craft(const Ref<EEIngredientRef> &mysterious) {
        EECrafted *h = effect_engine_craft(engine, mysterious->handle);
        if (!h) return Ref<EECraftedRef>();
        Ref<EECraftedRef> r; r.instantiate(); r->handle = h;
        return r;
    }
    // { "id": String, "exponents": PackedInt32Array } — empty Dictionary if id unknown.
    Dictionary get_alter_object(const String &id) const {
        int n = effect_engine_domain_count(engine);          // one exponent per domain
        PackedInt32Array ex; ex.resize(n);
        int written = effect_engine_alter_exponents(engine, id.utf8().get_data(), ex.ptrw(), n);
        if (written < 0) return Dictionary();                // unknown id → last_error()
        Dictionary d; d["id"] = id; d["exponents"] = ex;
        return d;
    }
    PackedStringArray list_alter_objects() const {
        PackedStringArray out;
        int c = effect_engine_alter_object_count(engine);
        for (int i = 0; i < c; ++i) out.push_back(String(effect_engine_alter_object_id(engine, i)));
        return out;
    }
protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("load", "path"), &EffectEngineGD::load);
        ClassDB::bind_method(D_METHOD("last_error"), &EffectEngineGD::last_error);
        ClassDB::bind_method(D_METHOD("get_source", "id", "tier"), &EffectEngineGD::get_source);
        ClassDB::bind_method(D_METHOD("mix", "ingredients", "op", "brew_time"), &EffectEngineGD::mix);
        ClassDB::bind_method(D_METHOD("subtract", "base", "subtractor", "time"), &EffectEngineGD::subtract);
        ClassDB::bind_method(D_METHOD("alter", "target", "alter_id"), &EffectEngineGD::alter);
        ClassDB::bind_method(D_METHOD("craft", "mysterious"), &EffectEngineGD::craft);
        ClassDB::bind_method(D_METHOD("get_alter_object", "id"), &EffectEngineGD::get_alter_object);
        ClassDB::bind_method(D_METHOD("list_alter_objects"), &EffectEngineGD::list_alter_objects);
    }
};