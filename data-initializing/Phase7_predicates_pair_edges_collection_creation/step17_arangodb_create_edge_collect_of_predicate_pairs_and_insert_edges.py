from arango import ArangoClient

# Connect to destination DB (already containing WatdivDocument + predicate edges)
# client = ArangoClient()

client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')



edge_collections = {
    col['name']: db.collection(col['name'])
    for col in db.collections()
    if col['type'] == 'edge'
}

edge_collections1 = edge_collections.copy()

buffers = {}
batch_size = 1000



def add_edge(pair_name, edge_doc, collection):
    if pair_name not in buffers:
        buffers[pair_name] = []

    buffers[pair_name].append(edge_doc)

    if len(buffers[pair_name]) >= batch_size:
        collection.insert_many(
            buffers[pair_name],
            overwrite_mode="ignore",
            silent=True
        )
        buffers[pair_name].clear()


def flush_all(buffers, edge_collections):
    """
    Flush all buffers to their respective edge collections.
    """
    for pair_name, buffer in buffers.items():
        if buffer:  # only if there are remaining edges
            try:
                edge_collections[pair_name].insert_many(
                    buffer,
                    overwrite_mode="ignore",  # skip duplicates
                    silent=True
                )
                print(f"✅ Flushed {len(buffer)} remaining edges to {pair_name}")
            except Exception as e:
                print(f"⚠️ Failed to flush {pair_name}: {e}")
            buffer.clear()  # clear after insert
    buffers ={}


# ------------------------------------------------------------

def create_predicate_pair_edges():
    watdiv_docs = db.collection("WatdivDocument")

    for p1, edge_coll in edge_collections.items():
        # Skip already pair collect ions (avoid infinite growth)
        if p1 != "mo:performed_in" and "_" in p1:
            continue

        print(f"Processing predicate edges: {p1}")

        m = 0
        # cursor = edge_coll.all()
        # for edge in cursor:
        # for edge in edge_coll.all():
        for edge in db.aql.execute(f"FOR e IN `{p1}` RETURN e", ttl=3600, batch_size=5000):
            src = edge["_from"]
            dst = edge["_to"]
            # print(src)
            # print(m)
            # m+=1
            dst_key = dst.split("/")[-1]
            dst_doc = watdiv_docs.get(dst_key)
            if not dst_doc:
                continue

            # Loop over predicates in destination document
            for p2, value in dst_doc.items():
                if p2 in ["_id", "_key", "_rev", "list_setFilter", "list_setFilter_count", "subject"]:
                    continue
                if p2.endswith("_count"):
                    continue

                # # sanitize name for collection (ArangoDB forbids ':')
                # pair_name = f"{p1}_{p2}".replace(":", "_")
                pair_name = f"pair_{p1}_{p2}"

                # ensure collection exists
                if pair_name not in edge_collections1:
                    
                    db.create_collection(pair_name, shard_count=3, edge=True)
                    edge_collections1[pair_name] = db.collection(pair_name)

                    try:
                        edge_collections1[pair_name].add_persistent_index(
                            fields=["_from", "_to", "_key"],
                            unique=True
                        )
                        print(f"✅ Created edge collection {pair_name} with unique (_from, _to) index.")
                    except Exception as e:
                        print(f"⚠️ Could not create index on {pair_name}: {e}")


                edge_doc = {
                        "_from": src,
                        "_to": dst,
                    }
                try:
                    # edge_collections1[pair_name].insert(edge_doc)
                    add_edge(pair_name, edge_doc, edge_collections1[pair_name])
                except Exception:
                    pass  # ignore duplicates
        
        flush_all(buffers, edge_collections1)

# ------------------------------------------------------------
create_predicate_pair_edges()
print("✅ Predicate-pair edges created.")
