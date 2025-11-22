import json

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

# Load RDF data from the file (assuming N-Triples format with tab-separated values)
# input_file = "watdiv/watdiv.100K/data/watdiv.100K.nt"
input_file = "watdiv/watdiv.10M/watdiv.10M.nt"
lines=[]

with open(input_file, "r") as file:
    lines = file.readlines()


triples = []

# Process each line (triple) in the RDF file
for line in lines:
    # Strip unnecessary characters and split by tabs
    s, p, o = line.strip('\n').strip().split("\t")[:3]
    s, p, o = s.strip("<>"), p.strip("<>"), o.strip("<> .")

    # Store the triple
    triples.append((s, p, o))


print("Namespaces and prefixes have been saved to namespaces.json.")

# Apply namespaces to the triples (transform URIs to QNames)
transformed_triples = []
for s, p, o in triples:
    for prefix, ns in namespace_dict.items():
        if s.startswith(ns):
            s = s.replace(ns, prefix + ":")
        if p.startswith(ns):
            p = p.replace(ns, prefix + ":")
        if o.startswith(ns):
            o = o.replace(ns, prefix + ":")
    transformed_triples.append((s, p, o))

# Save the transformed triples to a file
# output_file = "watdiv/watdiv.100K/data/watdiv.100K_with_standard_namespaces.nt"
output_file = "watdiv/watdiv.10M/watdiv.10M_with_standard_namespaces.nt"
with open(output_file, "w") as file:
    for s, p, o in transformed_triples:
        file.write(f"{s}\t{p}\t{o} .\n")

print(f"Transformed triples have been saved to {output_file}.")















# # Define the namespaces and prefixes
# # Define the namespaces and their corresponding URIs
# namespaces = {
#     "dc": "http://purl.org/dc/terms/",
#     "foaf": "http://xmlns.com/foaf/",
#     "gr": "http://purl.org/goodrelations/",
#     "gn": "http://www.geonames.org/ontology#",
#     "mo": "http://purl.org/ontology/mo/",
#     "og": "http://ogp.me/ns#",
#     "rev": "http://purl.org/stuff/rev#",
#     "rdf": "http://www.w3.org/1999/02/22-rdf-syntax-ns#",
#     "rdfs": "http://www.w3.org/2000/01/rdf-schema#",
#     "sorg": "http://schema.org/",
#     "wsdbm": "http://db.uwaterloo.ca/~galuc/wsdbm/"
# }

# # Function to shorten URIs using the namespace mappings
# def shorten_uri(uri, namespaces):
#     for prefix, ns in namespaces.items():
#         if uri.startswith(ns):
#             return uri.replace(ns, f"{prefix}:")
#     return f"<{uri}>"  # Return full URI in angle brackets if no match

# # Function to convert the N-Triples to a prefixed format
# def convert_nt_to_prefixed(input_file, output_file):
#     result = []

#     # Read the input file and process each line
#     with open(input_file, 'r') as infile:
#         for line in infile:
#             if not line.strip():  # Skip empty lines
#                 continue

#             # Split the triple into subject, predicate, and object
#             parts = line.split('\t')
#             if len(parts) == 3:
#                 subj, pred, obj = parts
#                 subj = shorten_uri(subj.strip("<>"), namespaces)
#                 pred = shorten_uri(pred.strip("<>"), namespaces)
#                 obj = shorten_uri(obj.rstrip(' .').strip("<>"), namespaces)

#                 # Append the formatted triple
#                 result.append(f"{subj} {pred} {obj} .")

#     # Write the result to the output file
#     with open(output_file, 'w') as outfile:
#         outfile.write("\n".join(result))

# # File paths
# input_file = "watdiv/watdiv.10M/watdiv.10M.nt"   # Replace with your input file path
# output_file = "watdiv/watdiv.10M/watdiv.10M_with_standard_namespaces.nt" # Replace with your output file path

# # Convert the input file to prefixed format and save it to the output file
# convert_nt_to_prefixed(input_file, output_file)

# print(f"Conversion complete! N-Triple saved to {output_file}")

