from arango import ArangoClient

# Namespace dictionary
namespace_dict = {
    "dc": "http://purl.org/dc/terms/",
    "foaf": "http://xmlns.com/foaf/",
    "gr": "http://purl.org/goodrelations/",
    "gn": "http://www.geonames.org/ontology#",
    "mo": "http://purl.org/ontology/mo/",
    "og": "http://ogp.me/ns#",
    "rev": "http://purl.org/stuff/rev#",
    "rdf": "http://www.w3.org/1999/02/22-rdf-syntax-ns#",
    "rdfs": "http://www.w3.org/2000/01/rdf-schema#",
    "sorg": "http://schema.org/",
    "wsdbm": "http://db.uwaterloo.ca/~galuc/wsdbm/"
}

def convert_to_prefixed(uri, namespace_dict):
    """Convert a URI to its prefixed form if it matches a namespace."""
    for prefix, namespace in namespace_dict.items():
        if uri.startswith('<' + namespace):
            return uri.replace('<' + namespace, prefix + ":").rstrip('>')
    return uri

def convert_triples_to_prefixed(triples, namespace_dict):
    """Convert subject, predicate, and object URIs to prefixed form."""
    prefixed_triples = []
    
    for subject, predicate, object_ in triples:
        subject_prefixed = convert_to_prefixed(subject, namespace_dict)
        predicate_prefixed = convert_to_prefixed(predicate, namespace_dict)
        object_prefixed = convert_to_prefixed(object_, namespace_dict)
        prefixed_triples.append((subject_prefixed, predicate_prefixed, object_prefixed))
    
    return prefixed_triples



def parse_and_convert(file_path, namespace_dict):
    """Parse the .nt file and convert URIs to prefixed form."""
    triples = []
    
    with open(file_path, 'r', encoding='utf-8') as file:
        for line in file:
            parts = line.split(maxsplit=3)
            if len(parts) > 2:
                subject = parts[0]
                predicate = parts[1]
                object_ = parts[2]
                triples.append((subject, predicate, object_))
    
    return convert_triples_to_prefixed(triples, namespace_dict)



def find_connected_subjects(triples):
    """Identify connections where one subject is connected to another subject."""
    subjects = set([triple[0] for triple in triples])  # Set of all subjects
    edges = []

    for triple in triples:
        subject, predicate, object_ = triple
        if object_ in subjects:  # Check if the object is another subject
            edges.append((subject, object_, predicate))  # Connect them with the predicate as edge label
    
    return edges

def ensure_collection(db, name, number_shards, edge=False):
    """Ensure the given collection exists, with configurable shards and replication."""
    if db.has_collection(name):
        return db.collection(name)
    else:
        return db.create_collection(
            name=name,
            edge=edge,
            shard_count= number_shards
        )




def save_edges_to_arangodb(edges):
    """Insert connected subjects as edges into ArangoDB."""
    # Initialize the ArangoDB client
    # client = ArangoClient()
    client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)



    # Connect to the created database
    db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


    subject_to_key = {}
    cursor = db.aql.execute("""
        FOR doc IN WatdivDocument
            FILTER HAS(doc, "subject")
            RETURN { subject: doc.subject, key: doc._id }
    """)

    for item in cursor:
        subject_to_key[item["subject"]] = item["key"]

    
    edge_collections={}

    # Retrieve edge collections (edge definitions)
    # for edge_def in graph.edge_definitions():
    #     edge_collections[edge_def['edge_collection']]=graph.edge_collection(edge_def['edge_collection'])

    # edge_collections = {}
    for col in db.collections():
        if col['type'] == 'edge':
            edge_collections[col['name']] = db.collection(col['name'])

    # Insert connections as edges
    for edge in edges:
        
        subject1, subject2, predicate = edge

        if predicate not in edge_collections:
            
            # edge_collection = graph.edge_collection(predicate)

            edge_collection = ensure_collection(db, predicate, 3, edge=True)

            edge_collections[predicate]= edge_collection
            

            edge_collection.insert({
                '_from': f'{subject_to_key[subject1]}',
                '_to': f'{subject_to_key[subject2]}'
            })
        else:
            
            print(f"Inserting edge from {subject1} : {subject_to_key[subject1]} to {subject2} : {subject_to_key[subject2]} in collection {predicate}")

            print(f"edge_collections keys={edge_collections.keys()}") 

            edge_collections[predicate].insert({
                '_from': f'{subject_to_key[subject1]}',
                '_to': f'{subject_to_key[subject2]}'
            })

# Example usage
file_path = 'watdiv/watdiv.100K/data-source/watdiv.100K.nt'
# Step 1: Parse and convert triples to prefixed form
prefixed_triples = parse_and_convert(file_path, namespace_dict)

# Step 2: Find subjects that are connected to each other
edges = find_connected_subjects(prefixed_triples)

# Step 3: Save the connected subjects and their relationships (edges) in ArangoDB
save_edges_to_arangodb(edges)
print(edges)

# Now you have prefixed triples stored as edges in ArangoDB!


