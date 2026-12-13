extends SceneTree
## Packs the map sources the browser converts for itself, one .pck per map, for web/build.sh.
##
## The page's own pack holds only imported resources, and Godot imports a .bsp or a .wad into a
## scene rather than shipping the file, while the map converter reads the raw bytes. A pack written
## here holds the raw files at their res:// paths, so once the game loads it (WebMaps) the converter
## finds them exactly where it finds them in the editor. One per map keeps the first download to
## the map being played.
##
## Usage: godot --headless --script web/pack_maps.gd -- <project dir> <output dir>
## Writes <output dir>/<map>.pck for every maps/*.bsp and maps/*.glb, <output dir>/wads.pck with the project's
## .wad files, and prints the map names, one per line, to <output dir>/index.txt.


func _init() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() != 2:
		printerr("usage: godot --headless --script web/pack_maps.gd -- <project dir> <output dir>")
		quit(2)
		return
	var root: String = args[0].simplify_path()
	var out: String = args[1].simplify_path()
	DirAccess.make_dir_recursive_absolute(out)

	var wads: PackedStringArray = []
	for f in DirAccess.get_files_at(root):
		if f.to_lower().ends_with(".wad"):
			wads.append(f)
	if wads.is_empty() or not _pack(out.path_join("wads.pck"), root, wads):
		printerr("pack_maps: no .wad packed from %s" % root)
		quit(1)
		return

	var names: PackedStringArray = []
	for f in DirAccess.get_files_at(root.path_join("maps")):
		if not (f.ends_with(".bsp") or f.ends_with(".glb")):
			continue
		var map_name := f.get_basename()
		var files: PackedStringArray = []
		# The source (a .bsp, or a Blender map's .glb) and the sidecars baked into the scene.
		for rel in ["maps/%s.bsp", "maps/%s.glb", "maps/%s.txt", "maps/%s_readme.txt", "maps/%s.ww"]:
			var path: String = rel % map_name
			if FileAccess.file_exists(root.path_join(path)):
				files.append(path)
		if not _pack(out.path_join(map_name + ".pck"), root, files):
			quit(1)
			return
		names.append(map_name)
	names.sort()
	var index := FileAccess.open(out.path_join("index.txt"), FileAccess.WRITE)
	index.store_string("\n".join(names) + "\n")
	index.close()
	print("pack_maps: %d maps and %d WADs into %s" % [names.size(), wads.size(), out])
	quit(0)


func _pack(pck_path: String, root: String, rel_paths: PackedStringArray) -> bool:
	var packer := PCKPacker.new()
	if packer.pck_start(pck_path) != OK:
		printerr("pack_maps: cannot write %s" % pck_path)
		return false
	for rel in rel_paths:
		if packer.add_file("res://" + rel, root.path_join(rel)) != OK:
			printerr("pack_maps: cannot add %s" % rel)
			return false
	return packer.flush() == OK
