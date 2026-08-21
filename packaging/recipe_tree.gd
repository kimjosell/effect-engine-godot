class_name RecipeTree

static func fill(tree: Tree, ref, formatter := Callable()) -> TreeItem:
      return _node(tree, null, ref.get_recipe_tree(), formatter)

static func _node(tree: Tree, parent: TreeItem, node: Dictionary, fmt: Callable) -> TreeItem:
      var item := tree.create_item(parent)
      if fmt.is_valid(): fmt.call(item, node)
      else: _default(item, node)
      for child in node.get("children", []):
              _node(tree, item, child, fmt)
      return item

static func _default(item: TreeItem, node: Dictionary) -> void:
    var label := node["id"] as String
    match int(node["kind"]):
        0: label = "🍃 %s [%s]" % [node["id"], node["tier"]]
        1: label = "⚗️ mix:%s (t=%d)" % [node["operation_id"], int(node["time"])]
        2: label = "✨ alter:%s" % node["alter_object_id"]
        3: label = "➖ %s (t=%d)" % [node["operation_id"], int(node["time"])]
    item.set_text(0, label)
    item.set_text(1, str(node["dimensions"]))