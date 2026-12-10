import time
import osmnx as ox

# karachi is huge, so osmnx splits it into chunks (one request each).
# every finished chunk is saved in cache/, so if the server dies halfway,
# the next try only downloads what's missing.
# DON'T change the chunk size, or the saved chunks won't match anymore
ox.settings.requests_timeout = 600
ox.settings.use_cache = True

# which map to export: "giki" or "karachi"
AREA = "karachi"

if AREA == "giki":
    G = ox.graph_from_point((34.069, 72.644), dist=4000, network_type="drive")
    nodes_file = "data/nodes.csv"
    edges_file = "data/edges.csv"
else:
    nodes_file = "data/karachi_nodes.csv"
    edges_file = "data/karachi_edges.csv"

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

nodes[["y", "x"]].to_csv(nodes_file)
edges.reset_index()[["u", "v", "length"]].to_csv(edges_file, index=False)

print(len(nodes), "nodes,", len(edges), "edges")
