from arango import ArangoClient
from multiprocessing import Pool, cpu_count, current_process
from functools import partial


# Global variable in each worker
db = None
watdiv_object_doc_collection = None
edge_collections1 = None
# ------------------------------------------------------------
# Setup DB connection per process
# ------------------------------------------------------------
def get_db():
    # client = ArangoClient()
    client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)
    return client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


def init_worker():
    """
    This function runs once per worker process.
    Sets up a persistent DB connection.
    """
    global db, watdiv_object_doc_collection, edge_collections1
    db = get_db()
    print(f"[{current_process().name}] DB connected")

    watdiv_object_doc_collection = db.collection("WatdivObjectDocument")

    edge_collections1 = {
        col['name']: db.collection(col['name'])
        for col in db.collections()
        if col['type'] == 'edge'
    }


# ------------------------------------------------------------
# Worker function: process a single predicate edge collection
# ------------------------------------------------------------
def process_edge_collection(p1):

    global db, watdiv_object_doc_collection, edge_collections1
    # edge_collections1 = edge_collections.copy()

    buffers = {}
    batch_size = 5000

    def add_edge(pair_name, edge_doc, collection):
        if pair_name not in buffers:
            buffers[pair_name] = []
        buffers[pair_name].append(edge_doc)
        if len(buffers[pair_name]) >= batch_size:
            collection.insert_many(buffers[pair_name], overwrite_mode="ignore", silent=True)
            buffers[pair_name].clear()

    def flush_all():
        for pair_name, buffer in buffers.items():
            if buffer:
                try:
                    edge_collections1[pair_name].insert_many(buffer, overwrite_mode="ignore", silent=True)
                    print(f"[{p1}] ✅ Flushed {len(buffer)} remaining edges to {pair_name}")
                except Exception as e:
                    print(f"[{p1}] ⚠️ Failed to flush {pair_name}: {e}")
                buffer.clear()

    # ------------------------------------------------------------
    # Actual processing
    # ------------------------------------------------------------
    if p1 != "object_mo:performed_in" and ("object_" not in p1 or p1.count("_") > 1):
        return f"⏭️ Skipped {p1} (already a pair collection)"

    print(f"⚙️ Processing predicate edges: {p1}")

    for edge in db.aql.execute(f"FOR e IN `{p1}` RETURN e", ttl=3600, batch_size=5000):
        src = edge["_from"]
        dst = edge["_to"]

        dst_key = dst.split("/")[-1]
        dst_doc = watdiv_object_doc_collection.get(dst_key)
        if not dst_doc:
            continue

        for p2 in dst_doc.keys():
            if p2 in ["_id", "_key", "_rev", "list_object_setFilter", "list_object_setFilter_count", "object"]:
                continue
            if p2.endswith("_count") or p1.removeprefix("object_") == p2:
                continue

            pair_name = f"pair_{p1}_{p2}"

            if pair_name not in edge_collections1:
                db.create_collection(pair_name, shard_count=3, edge=True)
                edge_collections1[pair_name] = db.collection(pair_name)
                try:
                    edge_collections1[pair_name].add_persistent_index(fields=["_from", "_to", "_key"], unique=True)
                    print(f"[{p1}] ✅ Created edge collection {pair_name}")
                except Exception as e:
                    print(f"[{p1}] ⚠️ Could not create index on {pair_name}: {e}")

            edge_doc = {"_from": src, "_to": dst}
            try:
                add_edge(pair_name, edge_doc, edge_collections1[pair_name])
            except Exception:
                pass  # ignore duplicates

    flush_all()
    return f"✅ Done with {p1}"

# ------------------------------------------------------------
# Parallel execution with 4 processes
# ------------------------------------------------------------
if __name__ == "__main__":
    db = get_db()
    edge_collections = [
        col['name']
        for col in db.collections()
        if col['type'] == 'edge'
    ]

    # Use 4 cores (or less if fewer collections)
    num_workers = min(4, cpu_count())
    with Pool(processes=num_workers , initializer=init_worker) as pool:
        results = pool.map(process_edge_collection, edge_collections)

    print("\n".join(results))
    print("🎉 All predicate-pair edges created.")
