import osmnx as ox

G = ox.graph_from_point((34.069, 72.644), dist=4000, network_type="drive")
nodes, edges = ox.graph_to_gdfs(G)

nodes[["y", "x"]].to_csv("data/nodes.csv")
edges.reset_index()[["u", "v", "length"]].to_csv("data/edges.csv", index=False)

print(len(nodes), "nodes,", len(edges), "edges")