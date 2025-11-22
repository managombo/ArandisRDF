from arango import ArangoClient
import math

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
            # parts = line.split("\t", maxsplit=3)
            line = line.strip().rstrip('.').strip()
            parts = line.split('\t')  # Use tab as the delimiter
            if len(parts) != 3:
                print(f"Skipping malformed line: {line.strip()}")
                continue
            subject = parts[0].strip('"')
            predicate = parts[1].strip('"')
            object_ = parts[2].strip('"')
            triples.append((subject, predicate, object_))
    
    return convert_triples_to_prefixed(triples, namespace_dict)

def find_connected_subjects(triples):
    """Identify connections where one subject is connected to another subject."""
    subjects = set([triple[0] for triple in triples])  # Set of all subjects
    edges = []

    for triple in triples:
        subject, predicate, object_ = triple
        # if object_ in subjects:  # Check if the object is another subject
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


   #################################################
    # client = ArangoClient()
    # # Connect to the created database
    # db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

    # if not db.has_graph('watdiv10MGraph'):
    #     graph = db.create_graph('watdiv10MGraph')
    # else:
    #     graph = db.graph('watdiv10MGraph')

    # Initialize the ArangoDB client
    # client = ArangoClient()
    client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)



    # Connect to the created database
    db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


    # getObjectToKeyDocumentsQuery = """
    # FOR doc IN WatdivObjectDocument
    #     RETURN doc
    # """

    # object_to_key_documents=db.aql.execute(getObjectToKeyDocumentsQuery, ttl=31536000)

    subject_to_key = {}
    cursor = db.aql.execute("""
        FOR doc IN WatdivDocument
            FILTER HAS(doc, "subject")
            RETURN { subject: doc.subject, key: doc._id }
    """)

    for item in cursor:
        subject_to_key[item["subject"]] = item["key"]


    object_to_id_dict = {}
    cursor = db.aql.execute("""
        FOR doc IN WatdivObjectDocument
            FILTER HAS(doc, "object")
            RETURN { object: doc.object, key: doc._id }
    """)

    for item in cursor:
        object_to_id_dict[item["object"]] = item["key"]

    # object_to_id_dict={}

    # for doc in object_to_key_documents:
    #     if doc:
    #         object_to_id_dict[doc["object"]]=doc["_key"]
    
    #########################
    edge_collections={}

    # Retrieve edge collections (edge definitions)
    # for edge_def in graph.edge_definitions():
    #     edge_collections[edge_def['edge_collection']]=graph.edge_collection(edge_def['edge_collection'])

    for col in db.collections():
        if col['type'] == 'edge':
            edge_collections[col['name']] = db.collection(col['name'])
    ##########################
    # # Extract edge collection names
    # edge_collections = [edge_def['edge_collection'] for edge_def in edge_definitions]

    results_per_edge_collection={}

    print("Start formatting documents to insert")
    for edge in edges:
        
        subject1, object1, predicate = edge

        if predicate in results_per_edge_collection:
            results_per_edge_collection[predicate].append({
                "_from": f"{subject_to_key[subject1]}",
                "_to": f"{object_to_id_dict[object1]}"
            })
        else:
            results_per_edge_collection[predicate]=[{
                "_from": f"{subject_to_key[subject1]}",
                "_to": f"{object_to_id_dict[object1]}"
            }]

    print("End formatting documents to insert")

    number_of_edges=0
    for edge_collection_predicate in results_per_edge_collection.keys():
        print("Edge collection object_"+edge_collection_predicate+" size: "+str(len(results_per_edge_collection[edge_collection_predicate])))
        number_of_edges+=len(results_per_edge_collection[edge_collection_predicate])

    print("Number of edges="+str(number_of_edges))


    for edge_collection_predicate in results_per_edge_collection.keys():
        if "object_"+edge_collection_predicate not in edge_collections:
            # graph.create_edge_definition(
            #     edge_collection="object_"+edge_collection_predicate,
            #     from_vertex_collections=['WatdivDocument'],  # Starting point of edges
            #     to_vertex_collections=['WatdivObjectDocument']    # End point of edges
            # )
            
            # edge_collection = graph.edge_collection("object_"+edge_collection_predicate)

            edge_collection = ensure_collection(db, "object_"+edge_collection_predicate, 3, edge=True)

            edge_collections["object_"+edge_collection_predicate]= edge_collection
        
        print("Start insertion in object_"+edge_collection_predicate+"...")
        counter_limit=0
        while(counter_limit<len(results_per_edge_collection[edge_collection_predicate])):
            if(len(results_per_edge_collection[edge_collection_predicate])-counter_limit) > 100000:
                edge_collections["object_"+edge_collection_predicate].insert_many(results_per_edge_collection[edge_collection_predicate][counter_limit:counter_limit+100000])
                print("Insertion in object_"+edge_collection_predicate+"- part"+str(math.ceil(counter_limit/100000)+1)+"/"+str(math.ceil(len(results_per_edge_collection[edge_collection_predicate])/100000))+" done..")
                counter_limit+=100000
            else:
                edge_collections["object_"+edge_collection_predicate].insert_many(results_per_edge_collection[edge_collection_predicate][counter_limit:len(results_per_edge_collection[edge_collection_predicate])])
                counter_limit=len(results_per_edge_collection[edge_collection_predicate])
            # edge_collection.insert_many(results_per_edge_collection[edge_collection_predicate])
        # else:
        #     edge_collections["object_"+edge_collection_predicate].insert_many(results_per_edge_collection[edge_collection_predicate])
        print("Insertion in object_"+edge_collection_predicate+" done..")


# Example usage
file_path = 'watdiv/watdiv.100K/data-source/watdiv.100K.nt'
# Step 1: Parse and convert triples to prefixed form
prefixed_triples = parse_and_convert(file_path, namespace_dict)

# Step 2: Find subjects that are connected to each other
edges = find_connected_subjects(prefixed_triples)
print(len(edges))
# Step 3: Save the connected subjects and their relationships (edges) in ArangoDB
save_edges_to_arangodb(edges)
# print(edges)

# Now you have prefixed triples stored as edges in ArangoDB!


