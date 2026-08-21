# Effect Engine — cómo usar el plugin

Guía mínima para usarlo en tu proyecto de Godot 4.1+.

## Instalar

1. Descarga el `.zip` del [Release](../../releases).
2. Copia la carpeta `addons/effect_engine/` dentro de tu proyecto.
3. Reinicia Godot. Ya están disponibles las clases `EffectEngineGD`,
   `EEIngredientRef` y `EECraftedRef`. No compilas nada.

## Arrancar el motor

```gdscript
var engine = EffectEngineGD.new()
var path = ProjectSettings.globalize_path("res://addons/effect_engine/data/tea_alchemist_config-v1.0.0.json")
if not engine.load(path):
    push_error(engine.last_error())   # motivo del fallo
```

`load()` necesita una ruta real del disco → por eso el `globalize_path` sobre el
`res://`. Devuelve `false` si algo salió mal.

## Fabricar

```gdscript
var a = engine.get_source("chamomile", "standard")   # ingrediente base
var b = engine.get_source("chamomile", "standard")
var brew = engine.mix(a, b, "infuse", 30)            # mezcla (EEIngredientRef)
var alt  = engine.alter(brew, "sunlight")            # transforma con un alter object
var potion = engine.craft(brew)                      # cristaliza (EECraftedRef)
```

Cualquier método que devuelve un objeto devuelve **null** si falla → revisa
`engine.last_error()`.

## Leer resultados

```gdscript
potion.get_effect_id()        # String — "" = efecto nulo
potion.get_active_domains()   # { nombre_dominio: distancia }
brew.get_dimensions()         # PackedInt32Array [d0x,d0y,d0z, d1x,...]
```

## API completa

**`EffectEngineGD`**
| Método | Devuelve |
|---|---|
| `load(path)` / `last_error()` | `bool` / `String` |
| `get_source(id, tier)` | `EEIngredientRef` |
| `mix(a, b, op, brew_time)` | `EEIngredientRef` |
| `alter(target, alter_id)` | `EEIngredientRef` |
| `craft(mysterious)` | `EECraftedRef` |
| `get_alter_object(id)` | `Dictionary` `{ id, exponents }` (vacío si no existe) |
| `list_alter_objects()` | `PackedStringArray` |

**`EEIngredientRef`** — `get_dimensions()`, `get_recipe_tree()`
**`EECraftedRef`** — `get_effect_id()`, `get_active_domains()`, `get_recipe_tree()`

## Árbol de recetas

`get_recipe_tree()` devuelve un `Dictionary` anidado con la historia del objeto.
Cada nodo trae `kind`, `id`, `dimensions`; y según el tipo:

| `kind` | Tipo | Claves extra | Hijos |
|---|---|---|---|
| `0` | source (hoja) | `tier` | — |
| `1` | mix (binario) | `operation_id`, `time` | 2 |
| `2` | alter (unario) | `operation_id`, `alter_object_id` | 1 |

Pintar el árbol en un control `Tree`:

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

func mostrar(brew) -> void:
    $Tree.clear()
    _fill($Tree.create_item(), brew.get_recipe_tree())
```

En un nodo `kind == 2`, su `alter_object_id` sirve para `engine.get_alter_object(id)`
y ver con qué se alteró esa rama.
