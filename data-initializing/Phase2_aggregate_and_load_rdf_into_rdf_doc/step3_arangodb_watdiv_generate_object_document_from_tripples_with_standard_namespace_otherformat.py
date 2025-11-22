import json

# Specify the input file containing RDF triples
# input_file = "watdiv/watdiv.100K/data/watdiv.100K_with_standard_namespaces.nt"  # Replace with your actual file name
input_file = "watdiv/watdiv.10M/watdiv.10M_with_standard_namespaces.nt"  # Replace with your actual file name

# Initialize a dictionary to store the ArangoDB documents
arango_documents = {}

# Read and process each line (triple) in the input file
with open(input_file, "r") as file:
    for line in file:
        # Skip empty lines
        if not line.strip():
            continue
        
        # Remove the trailing period and split the line into subject, predicate, and object
        line = line.strip().rstrip('.').strip()
        parts = line.split('\t')  # Use tab as the delimiter
        parts=parts[::-1]

        # Check if we have exactly 3 parts (subject, predicate, object)
        if len(parts) != 3:
            print(f"Skipping malformed line: {line.strip()}")
            continue

        obj_str, pred_str, subj_str = parts

        # Remove angle brackets from subject and predicate, and quotes from object
        obj_str = obj_str.strip('"')
        pred_str = pred_str.strip('"')
        subj_str = subj_str.strip('"')

        # Initialize a new document if the subject is not already in the dictionary
        if obj_str not in arango_documents:
            arango_documents[obj_str] = {"object": obj_str}

        # Append the object to the list for the corresponding predicate
        if pred_str in arango_documents[obj_str]:
            arango_documents[obj_str][pred_str].append(subj_str)
        else:
            arango_documents[obj_str][pred_str] = [subj_str]

# Convert the dictionary to a list of documents
arango_documents_list = list(arango_documents.values())

# Output the documents to a JSON file
# with open("watdiv/watdiv.100K/data-to-load/watdiv.100K_objects_documents_with_standard_namespaces_otherformat.json", "w") as outfile:
with open("watdiv/watdiv.10M/data-to-load/watdiv10M_objects_documents_with_standard_namespaces_otherformat.json", "w") as outfile:
    json.dump(arango_documents_list, outfile, indent=4)

# print("ArangoDB documents have been written to watdiv/watdiv.100K/data/watdiv.100K_objects_documents_with_standard_namespaces_otherformat.json")
print("ArangoDB documents have been written to watdiv/watdiv.10M/data-to-load/watdiv10M_objects_documents_with_standard_namespaces_otherformat.json")


