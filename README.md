# Effect Engine — GDExtension para Godot 4

Motor de alquimia para Godot 4.1+: mezcla ingredientes, altéralos, craftea
efectos e inspecciona el **árbol binario de recetas**. Escrito en C++ como
GDExtension.

**Plataformas:** macOS (universal), Linux x86_64, Windows x86_64.

## Instalación

1. Descarga el `.zip` de la última [Release](../../releases).
2. Copia la carpeta `addons/effect_engine/` dentro de tu proyecto de Godot.
3. Reinicia Godot. Las clases `EffectEngineGD`, `EEIngredientRef` y
   `EECraftedRef` ya están disponibles en GDScript. No hay que compilar nada.

## Uso rápido

```gdscript
var engine = EffectEngineGD.new()
var path = ProjectSettings.globalize_path("res://addons/effect_engine/data/tea_alchemist_config-v1.0.0.json")
if not engine.load(path):
    push_error(engine.last_error()); return

var a = engine.get_source("chamomile", "standard")
var b = engine.get_source("chamomile", "standard")
var brew = engine.mix(a, b, "infuse", 30)     # EEIngredientRef
var potion = engine.craft(brew)               # EECraftedRef
print(potion.get_effect_id())                 # "" = efecto nulo
print(potion.get_active_domains())            # { domain: distancia }
```

### API

**`EffectEngineGD`**
- `load(path) -> bool` · `last_error() -> String`
- `get_source(id, tier) -> EEIngredientRef`
- `mix(a, b, op, brew_time) -> EEIngredientRef`
- `alter(target, alter_id) -> EEIngredientRef`
- `craft(mysterious) -> EECraftedRef`
- `get_alter_object(id) -> Dictionary` · `list_alter_objects() -> PackedStringArray`

**`EEIngredientRef`** · `get_dimensions() -> PackedInt32Array` · `get_recipe_tree() -> Dictionary`
**`EECraftedRef`** · `get_effect_id()` · `get_active_domains()` · `get_recipe_tree()`

### Árbol de recetas

`get_recipe_tree()` devuelve un `Dictionary` anidado con la historia del objeto.
Cada nodo trae `kind`, `id`, `dimensions`; según el tipo:

| `kind` | Tipo | Claves extra | Hijos |
|---|---|---|---|
| `0` | source (hoja) | `tier` | — |
| `1` | mix (binario) | `operation_id`, `time` | 2 |
| `2` | alter (unario) | `operation_id`, `alter_object_id` | 1 |

```gdscript
func _fill(item: TreeItem, node: Dictionary) -> void:
    var label := node["id"] as String
    match int(node["kind"]):
        0: label = "🍃 %s [%s]" % [node["id"], node["tier"]]
        1: label = "⚗️ mix:%s (t=%d)" % [node["operation_id"], int(node["time"])]
        2: label = "✨ alter:%s" % node["alter_object_id"]
    item.set_text(0, label)
    item.set_text(1, str(node["dimensions"]))
    for child in node.get("children", []):
        _fill($Tree.create_item(item), child)
```

## Compilar desde el fuente (opcional)

Solo si quieres modificar la extensión. Los usuarios normales no lo necesitan.

```sh
git clone --recursive <url-del-repo>
cd effect-engine-godot
scons                       # compila para tu plataforma → project/bin/
```

CI (`.github/workflows/release.yml`) compila las 3 plataformas y publica el zip
en cada tag `v*`.

## Licencia

MIT — ver [LICENSE](LICENSE).
