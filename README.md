# Effect Engine — GDExtension for Godot 4

Alchemy engine for Godot 4.1+: mix ingredients, subtract and alter them, craft
effects, and inspect the **recipe tree**. Written in C++ as a GDExtension.

**Platforms:** macOS (universal), Linux x86_64, Windows x86_64.

## Installation

1. Download the `.zip` from the latest [Release](../../releases).
2. Copy the `addons/effect_engine/` folder into your Godot project.
3. Restart Godot. The `EffectEngineGD`, `EEIngredientRef` and `EECraftedRef`
   classes are now available in GDScript. Nothing to compile.

## Quick start

```gdscript
var engine = EffectEngineGD.new()
var path = ProjectSettings.globalize_path("res://addons/effect_engine/data/tea_alchemist_config-v1.0.0.json")
if not engine.load(path):
    push_error(engine.last_error()); return

var a = engine.get_source("sage", "standard")
var b = engine.get_source("basil", "standard")
var ingredients = [a, b]
var brew = engine.mix(ingredients, "add", 30)  # EEIngredientRef
var potion = engine.craft(brew)                # EECraftedRef
print(potion.get_effect_id())                  # "" = null effect
print(potion.get_active_domains())             # { domain: distance }
```

Source ids, tiers and operation ids all come from your config file. The bundled
`tea_alchemist_config-v1.0.0.json` ships the sources `basil`, `rosemary`, `sage`
and `bay` (tier `standard`) and the operations `add`, `subtract`, `multiply` and
`alter`.

### API

**`EffectEngineGD`**
- `load(path) -> bool` · `last_error() -> String`
- `get_source(id, tier) -> EEIngredientRef`
- `mix(ingredients, op, brew_time) -> EEIngredientRef`
- `subtract(base, subtractor, brew_time) -> EEIngredientRef`
- `alter(target, alter_id) -> EEIngredientRef`
- `craft(mysterious) -> EECraftedRef`
- `get_alter_object(id) -> Dictionary` · `list_alter_objects() -> PackedStringArray`

**`EEIngredientRef`** · `get_dimensions() -> PackedInt32Array` · `get_recipe_tree() -> Dictionary`
**`EECraftedRef`** · `get_effect_id()` · `get_active_domains()` · `get_recipe_tree()`

### Recipe tree

`get_recipe_tree()` returns a nested `Dictionary` with the object's history.
Every node carries `kind`, `id` and `dimensions`; depending on the type:

| `kind` | Type | Extra keys | Children |
|---|---|---|---|
| `0` | source (leaf) | `tier` | — |
| `1` | mix | `operation_id`, `time` | N |
| `2` | alter | `operation_id`, `alter_object_id` | 1 |
| `3` | subtract | `operation_id`, `time` | 2 |

```gdscript
func _fill(item: TreeItem, node: Dictionary) -> void:
    var label := node["id"] as String
    match int(node["kind"]):
        0: label = "🍃 %s [%s]" % [node["id"], node["tier"]]
        1: label = "⚗️ mix:%s (t=%d)" % [node["operation_id"], int(node["time"])]
        2: label = "✨ alter:%s" % node["alter_object_id"]
        3: label = "➖ %s (t=%d)" % [node["operation_id"], int(node["time"])]
    item.set_text(0, label)
    item.set_text(1, str(node["dimensions"]))
    for child in node.get("children", []):
        _fill($Tree.create_item(item), child)
```

## Building from source (optional)

Only if you want to modify the extension. Regular users don't need this.

```sh
git clone --recursive <repo-url>
cd effect-engine-godot
scons                       # builds for your platform → project/bin/
```

CI (`.github/workflows/release.yml`) builds all 3 platforms and publishes the
zip on every `v*` tag.

## License

MIT — see [LICENSE](LICENSE).
