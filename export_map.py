import time
import osmnx as ox

# karachi is huge, so osmnx splits it into chunks (one request each).
# every finished chunk is saved in cache/, so if the server dies halfway,
# the next try only downloads what's missing.
# DON'T change the chunk size, or the saved chunks won't match anymore
ox.settings.use_cache = True

# which map to export: "giki" or "karachi"
AREA = "giki"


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


if AREA == "giki":
    G = ox.graph_from_point((34.069, 72.644), dist=4000, network_type="drive")
    nodes_file = "data/giki/nodes.csv"
    edges_file = "data/giki/edges.csv"
else:
    nodes_file = "data/karachi/nodes.csv"
    edges_file = "data/karachi/edges.csv"

    # timeout goes into the overpass query, so only bump it for karachi (giki cache used the default)
    ox.settings.requests_timeout = 600

    # overpass server is often overloaded, so keep retrying with longer waits
    G = None
    wait = 60
    for attempt in range(1, 11):
        print("Attempt", attempt, "- downloading Karachi (finished chunks load from cache)...")
        try:
            G = ox.graph_from_place("Karachi, Pakistan", network_type="drive")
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
edges.reset_index()[["u", "v", "length", "roadClass"]].to_csv(edges_file, index=False)

print(len(nodes), "nodes,", len(edges), "edges")

counts = [0, 0, 0, 0, 0]
for level in road_classes:
    counts[level] = counts[level] + 1
for level in range(5):
    print("class", level, ":", counts[level])
