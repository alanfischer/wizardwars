extends RefCounted
## The browser's map sources: fetched from beside the page one map at a time, then converted here.
##
## The page's own pack leaves out every .bsp (Godot would ship the imported scene, not the file the
## converter reads), so web/build.sh writes each map's sources into maps/<name>.pck beside the page,
## and the WADs every map draws from into maps/wads.pck. Before a map is converted, fetch() downloads
## its pack into user:// (the browser's IndexedDB, so a map is downloaded once, not every visit)
## and mounts it over res://, where MapConverter looks for the .bsp as it does in the editor.
##
## Everything here is a no-op off the web: desktop builds find their sources on disk.
##
## No class_name: preloaded by its consumers (README, "class_name and preload").

const GameVersion = preload("res://godot/systems/game_version.gd")

## The maps the page offers, written beside the page's pack by web/build.sh.
const INDEX_PATH := "res://web_maps.txt"
const CACHE_DIR := "user://web_maps"

static var _mounted := {}  # pack file name -> true, once loaded this session


static func enabled() -> bool:
	return OS.has_feature("web")


## Map names the page can fetch, sorted; empty off the web.
static func available() -> Array[String]:
	var names: Array[String] = []
	if not enabled() or not FileAccess.file_exists(INDEX_PATH):
		return names
	for line in FileAccess.get_file_as_string(INDEX_PATH).split("\n", false):
		var map_name := line.strip_edges()
		if not map_name.is_empty():
			names.append(map_name)
	names.sort()
	return names


## Mounts the WADs and the map's sources, downloading whichever are not cached yet. True off the
## web, and true when both are mounted; false when a download failed. `parent` holds the
## HTTPRequest while it runs. `progress` is called with (bytes so far, total or -1).
static func fetch(parent: Node, map_name: String, progress := Callable()) -> bool:
	if not enabled():
		return true
	if not await _mount(parent, "wads.pck", progress):
		return false
	return await _mount(parent, map_name + ".pck", progress)


static func _mount(parent: Node, file_name: String, progress: Callable) -> bool:
	if _mounted.has(file_name):
		return true
	DirAccess.make_dir_recursive_absolute(CACHE_DIR)
	var local := CACHE_DIR.path_join(file_name)
	# A pack from another build of the page may name other sources: the build id keys the cache.
	var stamp := local + ".build"
	var build := GameVersion.build_id()
	var cached := FileAccess.file_exists(local) and FileAccess.file_exists(stamp) \
			and FileAccess.get_file_as_string(stamp).strip_edges() == build
	if not cached:
		var url := _page_dir() + "maps/" + file_name.uri_encode()
		Log.info("WebMaps: downloading %s" % url)
		# The body is written here rather than by download_file, so the file is whole and closed
		# before it is mounted: the request still holds its download file open when it reports.
		var http := HTTPRequest.new()
		http.use_threads = false
		# GitHub Pages sends the packs gzipped, and the browser unzips them on the way in; asked to
		# unzip what it is handed, the request fails on the second pass (RESULT_BODY_DECOMPRESS_FAILED).
		http.accept_gzip = false
		http.body_size_limit = 256 << 20
		parent.add_child(http)
		var ticker: Timer = null
		if progress.is_valid():
			ticker = Timer.new()
			ticker.wait_time = 0.25
			ticker.timeout.connect(func() -> void:
				progress.call(http.get_downloaded_bytes(), http.get_body_size()))
			parent.add_child(ticker)
			ticker.start()
		var err := http.request(url)
		var result: Array = [HTTPRequest.RESULT_CANT_CONNECT, 0]
		if err == OK:
			result = await http.request_completed
		if ticker:
			ticker.queue_free()
		http.queue_free()
		if err != OK or result[0] != HTTPRequest.RESULT_SUCCESS or result[1] != 200:
			push_warning("WebMaps: %s failed (request %s, result %s, HTTP %s)" % [
					url, error_string(err), result[0], result[1]])
			return false
		var body: PackedByteArray = result[3]
		var f := FileAccess.open(local, FileAccess.WRITE)
		if f == null:
			push_warning("WebMaps: cannot write %s: %s" % [local, error_string(FileAccess.get_open_error())])
			return false
		f.store_buffer(body)
		f.close()
		f = FileAccess.open(stamp, FileAccess.WRITE)
		f.store_string(build)
		f.close()
	if not ProjectSettings.load_resource_pack(local):
		push_warning("WebMaps: could not mount %s (%d bytes)" % [local, FileAccess.get_size(local)])
		DirAccess.remove_absolute(stamp)  # a bad download is fetched again next time
		return false
	_mounted[file_name] = true
	Log.info("WebMaps: mounted %s" % file_name)
	return true


## The page's directory URL, ending in "/": the packs sit beside index.html.
static func _page_dir() -> String:
	var href := str(JavaScriptBridge.eval("location.origin + location.pathname", true))
	return href.substr(0, href.rfind("/") + 1)
