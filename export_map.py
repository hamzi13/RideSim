import time
import osmnx as ox

# karachi is huge, so osmnx splits it into chunks (one request each).
# every finished chunk is saved in cache/, so if the server dies halfway,
# the next try only downloads what's missing.
# DON'T change the chunk size, or the saved chunks won't match anymore
ox.settings.use_cache = True

# which map to export: "giki" or "karachi"
AREA = "karachi"


def road_class(highway):
    # osmnx sometimes merges road pieces into a list, pick the biggest road
    if isinstance(highway, list):
        best = 4
        for item in highway:
            current = road_class(item)
            if current < best:
                best = current
        return best

    if not isinstance(highway, str):
        return 4

    if highway.endswith("_link"):
        highway = highway[:-5]

    if highway == "motorway" or highway == "trunk":
        return 0
    elif highway == "primary":
        return 1
    elif highway == "secondary":
        return 2
    elif highway == "tertiary":
        return 3
    else:
        return 4


def orient_coords(coords, u_pos, v_pos):
    # coords are (lon, lat); flip if the geometry starts at v instead of u
    first_x = coords[0][0]
    first_y = coords[0][1]

    dx_u = first_x - u_pos[0]
    dy_u = first_y - u_pos[1]
    dist_u = dx_u * dx_u + dy_u * dy_u

    dx_v = first_x - v_pos[0]
    dy_v = first_y - v_pos[1]
    dist_v = dx_v * dx_v + dy_v * dy_v

    if dist_v < dist_u:
        coords.reverse()
        return coords, True
    return coords, False


def download_graph(area):
    if area == "giki":
        return ox.graph_from_point((34.069, 72.644), dist=4000, network_type="drive_service")
    else:
        return ox.graph_from_place("Karachi, Pakistan", network_type="drive_service")


if AREA == "giki":
    nodes_file = "data/giki/nodes.csv"
    edges_file = "data/giki/edges.csv"
    shapes_file = "data/giki/shapes.csv"
else:
    nodes_file = "data/karachi/nodes.csv"
    edges_file = "data/karachi/edges.csv"
    shapes_file = "data/karachi/shapes.csv"

    # timeout goes into the overpass query, so only bump it for karachi (giki cache used the default)
    ox.settings.requests_timeout = 600
    # osmnx skips access=private roads by default, we want gated societies too (still skip access=no)
    ox.settings.default_access = '["access"!~"no"]'

# overpass server is often overloaded, so keep retrying with longer waits
G = None
wait = 60
for attempt in range(1, 11):
    print("Attempt", attempt, "- downloading", AREA, "(finished chunks load from cache)...")
    try:
        G = download_graph(AREA)
        break
    except Exception as error:
        print("Server problem:", str(error)[:150])
        print("Waiting", wait, "seconds before retrying...")
        time.sleep(wait)
        wait = wait * 2
        if wait > 600:
            wait = 600

if G is None:
    print("Gave up after 10 attempts. Try again later, cached chunks are kept.")
    exit()

nodes, edges = ox.graph_to_gdfs(G)

road_classes = []
for highway in edges["highway"]:
    road_classes.append(road_class(highway))
edges["roadClass"] = road_classes

nodes[["y", "x"]].to_csv(nodes_file)
edges_table = edges.reset_index()
edges_table[["u", "v", "length", "roadClass"]].to_csv(edges_file, index=False)

# dict of node (lon, lat) so we don't hit pandas .loc for every edge
node_pos = {}
for osmid, lon, lat in zip(nodes.index, nodes["x"], nodes["y"]):
    node_pos[osmid] = (lon, lat)

shape_points = 0
reversed_count = 0
with open(shapes_file, "w") as shapes_out:
    shapes_out.write("edge,lat,lon\n")
    edge_index = 0
    for u, v, geom in zip(edges_table["u"], edges_table["v"], edges_table["geometry"]):
        if geom is not None:
            coords = list(geom.coords)
            # skip first and last coords (those are already the u and v nodes)
            if len(coords) > 2:
                coords, was_reversed = orient_coords(coords, node_pos[u], node_pos[v])
                if was_reversed:
                    reversed_count = reversed_count + 1
                for point in coords[1:-1]:
                    lat = round(point[1], 6)
                    lon = round(point[0], 6)
                    shapes_out.write(f"{edge_index},{lat},{lon}\n")
                    shape_points = shape_points + 1
        edge_index = edge_index + 1

print(len(nodes), "nodes,", len(edges), "edges")

counts = [0, 0, 0, 0, 0]
for level in road_classes:
    counts[level] = counts[level] + 1
for level in range(5):
    print("class", level, ":", counts[level])

print(shape_points, "shape points,", reversed_count, "edges reversed")
