#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h> // Add this to fix strdup implicit declaration
#include <time.h>
#include <unistd.h>
#include <curl/curl.h> // For HTTP requests
#include <stdbool.h>
#include <hiredis/hiredis.h>

#include "parson.h"

#include <dirent.h>

// #include <sys/types.h>
// #include <sys/sysctl.h>

// #include <mach/mach.h>
// #include <mach/task.h>


#include <time.h>

#ifdef __APPLE__
#include <mach/mach.h>
#include <mach/task.h>
#endif

#include <curl/curl.h>
#include <cjson/cJSON.h>

// #include <regex.h>
#include <pcre.h>

// #include "uthash.h"

// #define MAX_NODES 1000

#define MAX_NAME_LENGTH 64
#define MAX_KEY_LENGTH 256

// Define constants for ArangoDB collection mappings
#define SET_FILTER_DOCUMENT "sf"
#define OBJECT_SET_FILTER_DOCUMENT "osf"
#define WATDIV_DOCUMENT "wd"
#define WATDIV_OBJECT_DOCUMENT "wod"
#define OBJECT_AS_ALSO_SUBJECT_SET_FILTER_DOCUMENT "oaassf"

// Define shortcuts for join costs
#define CHILDREN_JOINS_COST "cjc"
#define NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST "nscjc"
#define PARENTS_JOINS_COST "pjc"

#define MAX_PATH_LENGTH 30

#define NUM_NAMESPACES 11

#define MAX_PARENTS 20

#define MAX_QUERIES 20000
#define MAX_LINE_LENGTH 1024

#define MAX_FILTERS 40

#define MAX_NODES 20

#define MAX_TRIPLES 100
#define MAX_LENGTH 256

#define MAX_REDIS_KEYS 100

// Assuming `MAX_REDIS_KEY_LENGTH` and `MAX_LOG_MSG_LENGTH` are defined for buffer lengths
#define MAX_REDIS_KEY_LENGTH 256
#define MAX_LOG_MSG_LENGTH 512

#define MAX_DOC_COUNTER 100
#define MAX_QUERY_TEXT 1024
#define MAX_QUERY_NUM_TEXT_LENGTH 20

#define MAX_BENCHMARKS 100
#define MAX_RESULTS 1000

// #define ARANGO_URL "http://localhost:8529/_db/watdivGraphDBOneEdgePerCollection/_api/cursor"
// #define ARANGO_URL "http://localhost:8529/_db/watdivGraphDBOneEdgePerPredicatePair/_api/cursor"
// #define ARANGO_URL "http://localhost:8529/_db/watdivGraphDBOneEdgePerPredicatePairPhase2/_api/cursor"
#define ARANGO_URL "http://localhost:8529/_db/watdivGraphDBOneEdgePerPredicatePairDistributed/_api/cursor"
#define USER "root"
#define PASS ""

// Define constants
// #define QUERY_START 1

// #define QUERY_LIMIT 21

// #define QUERY_START 4
// #define QUERY_START 1
#define QUERY_START 1

// #define QUERY_LIMIT 100
// #define QUERY_LIMIT 11501
#define QUERY_LIMIT 1001

#define ITERATIONS 8
#define SLEEP_INTERVAL 100000 

#define SPARQL_ENDPOINT "http://localhost:8890/sparql"
#define GRAPH_URI "http://example.com/watdivprefixed"

#define FUSEKI_ENDPOINT "http://localhost:3030/watdivprefixed/query"

#define BLAZEGRAPH_URL "http://127.0.0.1:9999/blazegraph/sparql"

#define RDF4J_URL "http://localhost:8080/rdf4j-server/repositories/watdivprefixed"

#define MAX_QUERY_NUM   100000

pid_t pid;

int x = 0;

typedef struct
{
    const char *prefix;
    const char *uri;
} Namespace;

Namespace namespaces[NUM_NAMESPACES] = {
    {"dc", "http://purl.org/dc/terms/"},
    {"foaf", "http://xmlns.com/foaf/"},
    {"gr", "http://purl.org/goodrelations/"},
    {"gn", "http://www.geonames.org/ontology#"},
    {"mo", "http://purl.org/ontology/mo/"},
    {"og", "http://ogp.me/ns#"},
    {"rev", "http://purl.org/stuff/rev#"},
    {"rdf", "http://www.w3.org/1999/02/22-rdf-syntax-ns#"},
    {"rdfs", "http://www.w3.org/2000/01/rdf-schema#"},
    {"sorg", "http://schema.org/"},
    {"wsdbm", "http://db.uwaterloo.ca/~galuc/wsdbm/"}};



// Subject precedence list
const char *precedence_subject[] = {
    "sorg:legalName", "sorg:faxNumber", "gn:parentCountry", "sorg:trailer", "sorg:printPage",
    "sorg:printSection", "sorg:printEdition", "sorg:printColumn", "sorg:wordCount", "mo:conductor",
    "mo:performed_in", "sorg:numberOfPages", "mo:performer", "wsdbm:composer", "sorg:aggregateRating",
    "sorg:duration", "sorg:award", "mo:movement", "mo:opus", "sorg:paymentAccepted", "sorg:producer",
    "mo:producer", "mo:release", "sorg:bookEdition", "mo:record_number", "sorg:contactPoint",
    "sorg:openingHours", "sorg:datePublished", "sorg:expires", "gr:name", "gr:description",
    "sorg:employee", "sorg:director", "mo:artist", "sorg:publisher", "sorg:editor", "sorg:isbn",
    "sorg:contentSize", "sorg:caption", "sorg:author", "wsdbm:hits", "sorg:url", "sorg:jobTitle",
    "sorg:telephone", "sorg:language", "sorg:keywords", "sorg:text", "sorg:contentRating",
    "rev:totalVotes", "foaf:homepage", "sorg:description", "sorg:actor", "sorg:priceValidUntil",
    "sorg:nationality", "sorg:birthDate", "og:title", "gr:validFrom", "gr:validThrough",
    "dc:Location", "wsdbm:purchaseDate", "rev:title", "foaf:age", "wsdbm:hasGenre", "wsdbm:gender",
    "foaf:familyName", "foaf:givenName", "gr:serialNumber", "gr:includes", "sorg:eligibleQuantity",
    "sorg:email", "wsdbm:userId", "rev:text", "wsdbm:likes", "gr:offers", "rdf:type", "og:tag",
    "rev:hasReview", "wsdbm:makesPurchase", "rev:reviewer", "rev:rating", "wsdbm:purchaseFor",
    "wsdbm:subscribes", "sorg:eligibleRegion", "gr:price", "wsdbm:follows", "wsdbm:friendOf"
};
const int precedence_subject_size = sizeof(precedence_subject) / sizeof(precedence_subject[0]);

// Object precedence list
const char *precedence_object[] = {
    "sorg:legalName", "sorg:faxNumber", "gn:parentCountry", "sorg:trailer", "sorg:printSection",
    "sorg:printPage", "sorg:printEdition", "sorg:wordCount", "sorg:printColumn", "mo:conductor",
    "mo:performed_in", "sorg:numberOfPages", "wsdbm:composer", "mo:performer", "sorg:aggregateRating",
    "sorg:duration", "sorg:award", "mo:opus", "mo:movement", "sorg:paymentAccepted", "sorg:producer",
    "mo:producer", "mo:release", "sorg:bookEdition", "mo:record_number", "sorg:contactPoint",
    "sorg:openingHours", "sorg:datePublished", "sorg:expires", "gr:description", "gr:name",
    "sorg:employee", "sorg:director", "mo:artist", "sorg:publisher", "sorg:editor", "sorg:isbn",
    "sorg:contentSize", "sorg:caption", "sorg:author", "sorg:url", "wsdbm:hits", "sorg:jobTitle",
    "sorg:telephone", "sorg:language", "sorg:keywords", "sorg:text", "sorg:contentRating",
    "rev:totalVotes", "foaf:homepage", "sorg:description", "sorg:actor", "sorg:priceValidUntil",
    "sorg:nationality", "sorg:birthDate", "og:title", "gr:validFrom", "gr:validThrough",
    "dc:Location", "wsdbm:purchaseDate", "rev:title", "foaf:age", "wsdbm:hasGenre", "wsdbm:gender",
    "foaf:familyName", "foaf:givenName", "gr:includes", "sorg:eligibleQuantity", "gr:serialNumber",
    "sorg:email", "wsdbm:userId", "rev:text", "wsdbm:likes", "gr:offers", "rdf:type", "og:tag",
    "rev:hasReview", "wsdbm:makesPurchase", "rev:reviewer", "wsdbm:purchaseFor", "rev:rating",
    "wsdbm:subscribes", "sorg:eligibleRegion", "gr:price", "wsdbm:follows", "wsdbm:friendOf"
};
const int precedence_object_size = sizeof(precedence_object) / sizeof(precedence_object[0]);

// typedef struct {
//     const char *key;   // predicate string
//     int index;         // precedence rank
//     UT_hash_handle hh; // hash handle
// } PrecedenceEntry;

// PrecedenceEntry *precedence_map_subject = NULL;
// PrecedenceEntry *precedence_map_object = NULL;
// PrecedenceEntry *precedence_map = NULL;


// ----------- Data structure for bsearch -------------
typedef struct {
    const char *key;
    int index;
} PrecedenceEntry;

// Arrays for fast lookup
PrecedenceEntry *subject_lookup = NULL;
PrecedenceEntry *object_lookup = NULL;


    // Global variable for storing Redis key values

char *query_num_text;

CURLcode res;

// Logging utility
typedef struct
{
    FILE *file;
} Logger;

// Global logger variable
Logger *logger;

typedef struct
{
    int query_num;
    char *query;
} Query;

typedef struct GraphNode GraphNode;


typedef struct
{
    GraphNode *node;
    GraphNode *previous_node;
    char *predicate;
    bool isChild;
    bool hasChild;
    int filter_cost;
} Path_element;

// Structure for result data - here it could be a tuple
typedef struct
{
    float filter_cost;
    float occurrences_expand;
    Path_element* path;
} FilterResult;

// Structure to represent a tuple similar to (int, int, int, path_field_array)
typedef struct
{
    float expand_rate;
    float filter_cost;
    float occurrences_expand;
    Path_element* path_field; // Assuming fixed length for path_field for simplicity
} ResultTuple;

typedef struct
{
    char *for_loop;
    char *filters[MAX_FILTERS];
    char *attribute_loops[MAX_FILTERS];
    char *return_elements[MAX_FILTERS];
    int filter_count;
    int attribute_loop_count;
    int return_element_count;
} QueryText;

// Structure for a GraphNode
struct GraphNode
{
    char *name;                         // Variable, IRI, or literal
    GraphNode *children[MAX_NODES];     // Array of child nodes
    char *child_predicates[MAX_NODES];  // Array of predicates for child nodes
    GraphNode *parents[MAX_NODES];      // Array of parent nodes
    char *parent_predicates[MAX_NODES]; // Array of predicates for parent nodes
    int children_count;
    int parents_count;
    int setFilter;
    FilterResult min_filter_cost_path;
    bool isSubject;
    bool isConstant;
    int doc_counter;
    QueryText *query_text;
};

typedef struct
{
    char subject[MAX_LENGTH];
    char predicate[MAX_LENGTH];
    char object[MAX_LENGTH];
} Triple;

// Graph structure
typedef struct
{
    Triple triples[MAX_TRIPLES];
    int triples_count;
    GraphNode *nodes[MAX_NODES];
    int nodes_count;
} Graph;

typedef struct
{
    char *key;
    int value;
} RedisKeyValue;

RedisKeyValue redis_key_val[MAX_REDIS_KEYS];
int redis_key_count = 0;

// Collection to Redis key mapping structure
typedef struct
{
    const char *collection;
    const char *redis_key_start;
} CollectionToRedis;

// Redis attribute shortcut structure
typedef struct
{
    const char *attribute;
    const char *shortcut;
} RedisShortcut;

typedef struct
{
    int doc_counter;
    bool isSubject;
    bool isConstant;
    char *name;
    int setFilter;
    QueryText *query_text;
} NodeTuple;

typedef struct
{
    NodeTuple *node_tuples[MAX_DOC_COUNTER];
    int nodes_count;
} TraversalPath;

// Assuming these structures and functions are defined
// typedef struct
// {
//     time_t start_time;
//     double execution_time;
//     int number_of_results;
// } Benchmark;



typedef struct
{
    // Placeholder for ArangoDB result data structure
    // Add fields as required to store the result set.
    int result_count;
} ArangoDBResult;

typedef struct 
{
    char *data;
    size_t size;
} Response;

// Example mappings (you can add more as needed)
CollectionToRedis collection_to_redis[] = {
    {"setFilterDocument", SET_FILTER_DOCUMENT},
    {"objectSetFilterDocument", OBJECT_SET_FILTER_DOCUMENT},
    {"WatdivDocument", WATDIV_DOCUMENT},
    {"WatdivObjectDocument", WATDIV_OBJECT_DOCUMENT},
    {"objectAsAlSoSubjectSetFilterDocument", OBJECT_AS_ALSO_SUBJECT_SET_FILTER_DOCUMENT}};

// Example shortcuts (you can add more as needed)
RedisShortcut redis_shortcuts[] = {
    {"children_joins_cost", CHILDREN_JOINS_COST},
    {"not_forcibly_subject_type_join_children_joins_cost", NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST},
    {"parents_joins_cost", PARENTS_JOINS_COST}};

// Placeholder structures and functions
// typedef struct
// {
//     char *query;
// } BenchmarkResult;

typedef struct
{
    char *query_origin;
    char *query_num;
} BenchmarkEntry;

int query_count = 0;

typedef struct
{
    double start_time;
    double execution_time;
    int number_of_results;
} BenchmarkResult;

// Initial buffer size
#define INITIAL_BUFFER_SIZE 8192

// Struct to hold buffer and its properties
typedef struct
{
    char *data;
    size_t size;
    size_t capacity;
} DynamicBuffer;

// float filter_rate = 1.0; // Initial filter rate

// char buffer[20];

// void build_precedence_map(const char **list, int size, PrecedenceEntry **map);

int cmp_entry(const void *a, const void *b);

int get_precedence_index_fast(const char *attr, PrecedenceEntry *arr, int size);

PrecedenceEntry *build_lookup(const char **list, int size);

char *get_best_child_predicate(GraphNode *node, const char *exclude_predicate);

void init_logger(const char *filename);

void write_log(Logger *logger, const char *format, ...);

void close_logger(Logger *logger);

Query **read_queries_from_file(const char *input_file, int *count);

const char *shorten_uri(const char *uri);

GraphNode *find_or_add_node(Graph *graph, const char *name);

void add_child(GraphNode *parent, const char *predicate, GraphNode *child);



redisContext *connect_to_redis();

void add_redis_key_val(const char *key, int value);

int get_redis_key_value(const char *key);

const char *get_redis_key_prefix(const char *collection);

int get_redis_key(const char *key);

const char *get_redis_attribute_shortcut(const char *attribute);

void join_sorted_keys(char **keys, int key_count, char *output);

void get_redis_stat_data(Graph *graph, redisContext *redis_sock);

void swap(ResultTuple *a, ResultTuple *b);

void permute(ResultTuple *result_tuples, int start, int count, ResultTuple *min_result_tuple, int *is_first);

void modify_path_field(ResultTuple *result, const ResultTuple *next_result);

ResultTuple calculate_filter_ratio_from_node_branches_traversal(ResultTuple *result_tuples, int start_index, int length);

ResultTuple calculate_minimal_filter_ratio_from_node_branches_traversal_permutations(ResultTuple *result_tuples, int count);

// void print_result_tuple(ResultTuple *tuple);

void print_filter_result_tuple(FilterResult *tuple);

void print_result_tuple(ResultTuple *tuple);

void prepend_element(Path_element new_element, Path_element array[], int max_size);

void prepend_path_element_array(Path_element *new_element_array, Path_element array[], int max_size);

void print_Path_element_array(Path_element array[], int max_size);

FilterResult graph_traversal_to_calculate_min_filter_cost(GraphNode *node, GraphNode *previous_node, char *link_predicate, bool asChild);

bool start_graph_traversal_to_calculate_min_filter_cost(Graph *graph);

Path_element *select_min_filter_cost_path(Graph *graph);


int extract_triples_from_sparql(const char *query, Triple *triples, int max_triples);

void add_triple(Graph *graph, const char *subject, char *predicate, const char *object);

Graph *build_graph_from_sparql(const char *query);

char *replace(const char *str, const char *old_substr, const char *new_substr);

char *generate_AQL_from_SPARQL(Graph *graph);

static size_t write_callback(void *data, size_t size, size_t nmemb, void *userp);

// ArangoDBResult *execute_AQL_query(const char *query, int ttl_seconds);
int debug_callback(CURL *handle, curl_infotype type, char *data, size_t size, void *userptr);

// ArangoDBResult *execute_AQL_query(const char *query, const char *cursor_id, int ttl_seconds);

// ArangoDBResult *execute_AQL_query(const char *query, const char *cursor_id, int ttl_seconds, CURL *curl, CURLcode *res, Response *response);

ArangoDBResult *execute_AQL_query(const char *query, char *cursor_id, int ttl_seconds, CURL *curl, CURLcode *res, Response *response);

BenchmarkResult *execute_query_through_ArangoDB(const char *query, int iterations_count);

cJSON *benchmark_results_to_json(const BenchmarkResult *results, size_t count);

// void update_benchmark_result_in_arangodb(const char *query_origin, const char *query_num, const char *field_name, const char *result);
// void upsert_benchmark_result_in_arangodb(const char *collection_name, const char *query_origin, const char *query_num, const char *field_name, const char *sparql_query_content, cJSON *result);
void upsert_benchmark_result_in_arangodb(const char *collection_name, const char *query_origin, const char *query_num, const char *class_str, const char *field_name, const char *sparql_query_content, cJSON *result);
// void execute_query_through_Fuseki(const char *query, int iterations);
// void execute_query_through_Blazegraph(const char *query, int iterations);

void init_buffer(DynamicBuffer *buffer);

size_t write_callback_tentris(void *data, size_t size, size_t nmemb, void *userp);

void free_buffer(DynamicBuffer *buffer);

BenchmarkResult *execute_query_through_Tentris(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_virtuoso(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_virtuoso_test(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_Fuseki(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_Blazegraph(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_rdf_3x(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_GraphDB(const char *query, int iterations_count);

BenchmarkResult *execute_query_through_rdf4j(const char *query, int iterations_count);

bool is_query_excluded(const char *query_num);

// void get_process_memory_usage(pid_t pid);

void get_process_memory_usage();

void launch_benchmarks();



// Comparison function for bsearch
int cmp_entry(const void *a, const void *b) {
    return strcmp(((PrecedenceEntry*)a)->key, ((PrecedenceEntry*)b)->key);
}

// Build lookup array
PrecedenceEntry *build_lookup(const char **list, int size) {
    PrecedenceEntry *arr = malloc(size * sizeof(PrecedenceEntry));
    for (int i = 0; i < size; i++) {
        arr[i].key = list[i];
        arr[i].index = i;   // keep original precedence order
    }
    qsort(arr, size, sizeof(PrecedenceEntry), cmp_entry);
    return arr;
}

// Fast binary search lookup
int get_precedence_index_fast(const char *attr, PrecedenceEntry *arr, int size) {
    PrecedenceEntry key = { .key = attr, .index = -1 };
    PrecedenceEntry *found = bsearch(&key, arr, size, sizeof(PrecedenceEntry), cmp_entry);
    return found ? found->index : INT_MAX;
}


// Return the "best" child predicate by precedence (subject vs object)
char *get_best_child_predicate(GraphNode *node, const char *exclude_predicate) {
    // if (!node || node->children_count == 0) {
    //     return NULL;
    // }

    if (!node) {
        return NULL;
    }

    const char **list;
    int list_size;
    char *best_pred = NULL;
    int best_index = INT_MAX;

    // Pick precedence list based on subject/object role
    if (node->isSubject) {
        // list = precedence_subject;
        // list_size = precedence_subject_size;
        // precedence_map = precedence_map_subject;

        for (int i = 0; i < node->children_count; i++) {
            char *pred = node->child_predicates[i];
            if (!pred) continue;

            // Skip excluded predicate
            if (exclude_predicate && strcmp(pred, exclude_predicate) == 0) {
                continue;
            }

            // int idx = get_precedence_index(pred, list, list_size);
            int idx = get_precedence_index_fast(pred, subject_lookup, precedence_subject_size);
            if (idx < best_index) {
                best_index = idx;
                best_pred = pred;
            }
        }
    } else {
        // list = precedence_object;
        // list_size = precedence_object_size;
        // precedence_map = precedence_map_object;

        for (int i = 0; i < node->parents_count; i++) {
            char *pred = node->parent_predicates[i];
            if (!pred) continue;

            // Skip excluded predicate
            if (exclude_predicate && strcmp(pred, exclude_predicate) == 0) {
                continue;
            }

            // int idx = get_precedence_index(pred, list, list_size);
            int idx = get_precedence_index_fast(pred, object_lookup, precedence_object_size);
            if (idx < best_index) {
                best_index = idx;
                best_pred = pred;
            }
        }
    }


    return best_pred;
}


void init_logger(const char *filename) {
    // logger->file = fopen(filename, "w");
    logger->file = fopen(filename, "a");
    if (!logger->file) {
        fprintf(stderr, "Error opening log file: %s", filename);
        exit(EXIT_FAILURE);
    }
}

// Variadic logging function with string replacement
void write_log(Logger *logger, const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    // Allocate a buffer for the formatted message
    char message[10240];  // Adjust size as needed
    vsnprintf(message, sizeof(message), format, args); // Format the string with variables
    va_end(args);

    // Write the formatted message to the log file
    fprintf(logger->file, "%s\n", message);
    fflush(logger->file);

    // Also print the message to the terminal
    printf("%s\n", message);
}

void close_logger(Logger *logger) {
    if (logger->file) {
        fclose(logger->file);
        logger->file = NULL;
    }
}


// XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX

// Assuming this is for error handling/logging
void log_error(const char *message)
{
    fprintf(stderr, "Error: %s", message);
}

const char *shorten_uri(const char *uri)
{
    char* shortened_uri=malloc(256);

    // Check for NULL or empty URI and log an error
    if (uri == NULL || strlen(uri) == 0)
    {
        log_error("Invalid URI: input is NULL or empty");
        return NULL; // Return NULL to indicate an error
    }

    const char *stripped_uri = uri;

    // Remove surrounding "<>" if present
    if (uri[0] == '<' && uri[strlen(uri) - 1] == '>')
    {
        strncpy(shortened_uri, uri + 1, strlen(uri) - 2);
        shortened_uri[strlen(uri) - 2] = '\0';
        stripped_uri = shortened_uri;
    }
    else
    {
        strncpy(shortened_uri, uri, sizeof(shortened_uri) - 1);
        shortened_uri[sizeof(shortened_uri) - 1] = '\0';
    }

    // Check if the URI starts with "?"
    if (stripped_uri[0] == '?')
    {
        return stripped_uri; // Return as is if it's a variable
    }

    // Look for a matching namespace prefix (assuming `namespaces` and `namespace_count` are defined)
    for (int i = 0; i < NUM_NAMESPACES; i++)
    {
        if (strncmp(stripped_uri, namespaces[i].uri, strlen(namespaces[i].uri)) == 0)
        {
            snprintf(shortened_uri, sizeof(shortened_uri), "%s:%s",
                     namespaces[i].prefix, stripped_uri + strlen(namespaces[i].uri));
            return shortened_uri;
        }
    }

    // No prefix match found; return the original URI
    return stripped_uri;
}

// Helper function to create a new GraphNode
GraphNode *create_graph_node(const char *name) {
    GraphNode *node = (GraphNode *)malloc(sizeof(GraphNode));
    node->name = strdup(name);
    node->children_count = 0;
    node->parents_count = 0;
    node->setFilter = 0;
    node->isSubject = false;
    node->isConstant = name[0] != '?';
    return node;
}

// Helper to find or add a node to the graph
GraphNode *find_or_add_node(Graph *graph, const char *name) {
   //write_log(logger, "Check node: %s", name);
   //write_log(logger, "node count: %d", graph->nodes_count);

    for (int i = 0; i < graph->nodes_count; i++) {
       //write_log(logger, "Compare: %s - and: %s", graph->nodes[i]->name, name);

        if (strcmp(graph->nodes[i]->name, name) == 0) {
            return graph->nodes[i];
        }
    }
    // Node not found; create a new one
    GraphNode *new_node = create_graph_node(name);
    graph->nodes[graph->nodes_count++] = new_node;
    return new_node;
}

// Function to add a child node with a predicate
void add_child(GraphNode *parent, const char *predicate, GraphNode *child) {
    if (parent->children_count < MAX_NODES && child->parents_count < MAX_NODES) {
        // Add child to parent's children
        parent->children[parent->children_count] = child;
        parent->child_predicates[parent->children_count] = strdup(predicate);
        parent->children_count++;
        
        // Add parent to child's parents with predicate
        child->parents[child->parents_count] = parent;
        child->parent_predicates[child->parents_count] = strdup(predicate);
        child->parents_count++;
    } else {
       //write_log(logger,"Max children or parents limit reached for nodes %s or %s", parent->name, child->name);
    }
}


// Connect to Redis
redisContext *connect_to_redis()
{
    // redisContext *c = redisConnectUnix("/tmp/redis.sock");
    redisContext *c = redisConnectUnix("/var/run/redis/redis-server.sock");
    if (c == NULL || c->err)
    {
        if (c)
        {
            //printf("Redis connection error: %s", c->errstr);
            redisFree(c);
        }
        else
        {
            //printf("Redis connection error: cannot allocate context");
        }
    }
    return c;
}

// Helper function to add a Redis key-value pair
void add_redis_key_val(const char *key, int value) {
    if (redis_key_count < MAX_REDIS_KEYS) {
        redis_key_val[redis_key_count].key = strdup(key);
        redis_key_val[redis_key_count].value = value;
        redis_key_count++;
    }
}

// Helper function to add a Redis key-value pair
void reset_redis_array()
{
    memset(redis_key_val, 0, sizeof(redis_key_val));
    redis_key_count=0;
}

// Helper function to add a Redis key-value pair
int get_redis_key_value(const char *key)
{
    for(int i=0;i<redis_key_count;i++){
        if ((strcmp(redis_key_val[i].key, key)==0))
        {
            return redis_key_val[i].value;
        }
    }
    return 0;
}

// Helper function to get Redis key prefix from collection name
const char* get_redis_key_prefix(const char *collection) {
    for (int i = 0; i < (int)(sizeof(collection_to_redis) / sizeof(CollectionToRedis)); i++) {
        if (strcmp(collection_to_redis[i].collection, collection) == 0) {
            return collection_to_redis[i].redis_key_start;
        }
    }
    return NULL;
}

// Helper function to get a Redis key
int get_redis_key(const char *key) {
    for (int i = 0; i < redis_key_count; i++) {
        if (strcmp(redis_key_val[i].key, key) == 0) {
            return redis_key_val[i].value;
        }
    }
    return -1;  // Key not found
}

// Helper function to get Redis attribute shortcut
const char* get_redis_attribute_shortcut(const char *attribute) {
    for (int i = 0; i < (int)(sizeof(redis_shortcuts) / sizeof(RedisShortcut)); i++) {
        if (strcmp(redis_shortcuts[i].attribute, attribute) == 0) {
            return redis_shortcuts[i].shortcut;
        }
    }
    return NULL;
}

// ###################################



// Helper function to join sorted keys with underscores
void join_sorted_keys(char **keys, int key_count, char *output) {
    // Sort keys alphabetically
    for (int i = 0; i < key_count - 1; i++) {
        for (int j = i + 1; j < key_count; j++) {
            if (strcmp(keys[i], keys[j]) > 0) {
                char *temp = keys[i];
                keys[i] = keys[j];
                keys[j] = temp;
            }
        }
    }

    // Join sorted keys with underscores
    strcpy(output, keys[0]);
    for (int i = 1; i < key_count; i++) {
        strcat(output, "_");
        strcat(output, keys[i]);
    }
}

// // ################

// // Function to get Redis stats data based on nodes
void get_redis_stat_data(Graph *graph, redisContext *redis_sock)
{
    reset_redis_array();

   //write_log(logger, "Nodes description:");

    for (int i = 0; i < graph->nodes_count; i++) {
        GraphNode *node = graph->nodes[i];
        char attrib_list[MAX_KEY_LENGTH] = "";

       write_log(logger,"Node name: %s", node->name);
       //write_log(logger,"Node children:");

        for (int j = 0; j < node->children_count; j++) {
           //write_log(logger,"  Predicate: child name: %s", node->children[j]->name);
        }

       //write_log(logger,"Node parents:");
        for (int j = 0; j < node->parents_count; j++) {
           //write_log(logger,"  Predicate: parent name: %s", node->parents[j]->name);
        }

        if (node->isConstant) {
           //write_log(logger, "Node is constant");
            if (node->children_count > 0) {
                char key[MAX_KEY_LENGTH];
                snprintf(key, sizeof(key), "%s_%s:%s_count", WATDIV_DOCUMENT, node->name, node->child_predicates[0]);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);

                if (node->children[0]->children_count > 0) {
                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, node->child_predicates[0], CHILDREN_JOINS_COST, node->child_predicates[0]);
                } else {
                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, node->child_predicates[0], NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, node->child_predicates[0]);
                }
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);
            } else if (node->parents_count > 0) {
                char key[MAX_KEY_LENGTH];
                snprintf(key, sizeof(key), "%s_%s:%s_count", WATDIV_OBJECT_DOCUMENT, node->name, node->parent_predicates[0]);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);

                snprintf(key, sizeof(key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, node->parent_predicates[0], PARENTS_JOINS_COST, node->parent_predicates[0]);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);
            }
        } else if (node->children_count > 0) {
            // node->isSubject = 1; // Mark node as subject
           //write_log(logger,"+Node is subject");

            char *children_keys[node->children_count];
            for (int j = 0; j < node->children_count; j++) {
                children_keys[j] = node->child_predicates[j];
            }

            join_sorted_keys(children_keys, node->children_count, attrib_list);

           //write_log(logger,"attrib_list: %s", attrib_list);
            char key[MAX_KEY_LENGTH];
            snprintf(key, sizeof(key), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);
           //write_log(logger, "add key %s", key);
            add_redis_key_val(key, 0);

            for (int j = 0; j < node->children_count; j++) {
                GraphNode *child_node = node->children[j];
                GraphNode *parents[MAX_PARENTS];
                char *predicate = node->child_predicates[j];
                int parents_count = 0;

                for (int k = 0; k < child_node->parents_count; k++) {
                    if (strcmp(child_node->parents[k]->name, node->name) != 0) {
                        parents[parents_count++] = child_node->parents[k];
                    }
                }

                if (child_node->isConstant) {
                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);

                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, predicate, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);
                } else if (child_node->children_count > 0) {
                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);

                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, predicate, CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);
                } else if (parents_count > 0) {
                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);

                    snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, predicate, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, predicate);
                   //write_log(logger, "add key %s", key);
                    add_redis_key_val(key, 0);
                }
            }

            for (int j = 0; j < node->parents_count; j++) {
                char *predicate = node->parent_predicates[j];
                snprintf(key, sizeof(key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);

                snprintf(key, sizeof(key), "%s_%s:%s:%s", OBJECT_AS_ALSO_SUBJECT_SET_FILTER_DOCUMENT, predicate, PARENTS_JOINS_COST, predicate);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, 0);
            }

            snprintf(key, sizeof(key), "%s_%s_setfilter_val", SET_FILTER_DOCUMENT, attrib_list);
           //write_log(logger, "add key %s", key);
            add_redis_key_val(key, 0);
            
        } else if (node->parents_count > 1) {
           //write_log(logger,"+Node is object with more than two parents");

            // Prepare attrib_list as a sorted, underscore-joined string of parent predicates
            char *parent_keys[node->parents_count];
            for (int j = 0; j < node->parents_count; j++) {
                parent_keys[j] = node->parent_predicates[j];
            }

            // char attrib_list[MAX_KEY_LENGTH] = "";
            join_sorted_keys(parent_keys, node->parents_count, attrib_list);

           //write_log(logger,"attrib_list: %s", attrib_list);

            // Add keys to redis_key_val based on attrib_list and shortcuts
            char key[MAX_KEY_LENGTH];
            snprintf(key, sizeof(key), "%s_%s_object_setfilter_occurrences_count", OBJECT_SET_FILTER_DOCUMENT, attrib_list);
           //write_log(logger, "add key %s", key);
            add_redis_key_val(key, -1);

            for (int j = 0; j < node->parents_count; j++) {
                char *predicate = node->parent_predicates[j];

                // Add keys for each predicate based on attrib_list and shortcuts
                snprintf(key, sizeof(key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, -1);

                snprintf(key, sizeof(key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT,predicate,PARENTS_JOINS_COST, predicate);
               //write_log(logger, "add key %s", key);
                add_redis_key_val(key, -1);
            }

            // Final key for object_setfilter_val
            snprintf(key, sizeof(key), "%s_%s_object_setfilter_val", OBJECT_SET_FILTER_DOCUMENT, attrib_list);
           //write_log(logger, "add key %s", key);
            add_redis_key_val(key, -1);
        }
       //write_log(logger,"\n");
    }

    // clock_t start_time, end_time;
    // start_time = clock();

    // Construct the MGET command with all keys
    const char *argv[redis_key_count + 1];
    argv[0] = "MGET";  // Command
    for (int i = 0; i < redis_key_count; i++) {
        argv[i + 1] = redis_key_val[i].key;
    }

    // Execute the MGET command
    redisReply *reply = redisCommandArgv(redis_sock, redis_key_count + 1, argv, NULL);
    if (reply == NULL) {
       write_log(logger,"Error: Redis MGET command failed.");
        return;
    }

    // Process the MGET reply (an array of replies for each key)
    if (reply->type == REDIS_REPLY_ARRAY) {
        for (int i = 0; i < (int)reply->elements; i++) {
            //write_log(logger,"key %d:", i);
            redisReply *element = reply->element[i];
            if (element->type == REDIS_REPLY_STRING) {
                redis_key_val[i].value = atoi(element->str);  // Convert string to int
               write_log(logger,"%s: %s", redis_key_val[i].key, element->str);
            } else {
                redis_key_val[i].value = 0; // Assign -1 if the value is NULL
               write_log(logger,"%s: None", redis_key_val[i].key);
            }
        }
    }

    // Clean up reply
    freeReplyObject(reply);

    // Measure and print the execution time
    // end_time = clock();
    // double exec_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
//    //write_log(logger,"Redis execution time: %.6f seconds", exec_time);
    // #################################

   //write_log(logger,"Nodes description:");
    for (int i = 0; i < graph->nodes_count; i++) {
        GraphNode *node = graph->nodes[i];
        char attrib_list[MAX_KEY_LENGTH] = "";

        // If node is constant, it can be treated as a join
        if (node->isConstant) {
            continue;
        }
        // If node has children, it's considered a subject
        else if (node->children_count > 0) {
            node->isSubject = true;
           //write_log(logger,"+Node is subject");

            char *children_keys[node->children_count];
            for (int j = 0; j < node->children_count; j++) {
                children_keys[j] = node->child_predicates[j];
            }

            // char attrib_list[MAX_KEY_LENGTH] = {0};
            join_sorted_keys(children_keys, node->children_count, attrib_list);

           //write_log(logger,"attrib_list: %s", attrib_list);

            // Build Redis key and set `setFilter`
            char key[512];
            snprintf(key, sizeof(key), "%s_%s_setfilter_val", 
                     SET_FILTER_DOCUMENT, attrib_list);
            node->setFilter = get_redis_key(key);

           //write_log(logger,"setFilter= %d\n", node->setFilter);
        }
        // If node has no children but more than two parents
        else if (node->parents_count > 1) {
           //write_log(logger,"+Node is object with more than two parents");

            // Prepare attrib_list as a sorted, underscore-joined string of parent predicates
            char *parent_keys[node->parents_count];
            for (int j = 0; j < node->parents_count; j++) {
                parent_keys[j] = node->parent_predicates[j];
            }

            // char attrib_list[MAX_KEY_LENGTH] = "";
            join_sorted_keys(parent_keys, node->parents_count, attrib_list);
            
           //write_log(logger,"attrib_list: %s", attrib_list);

            // Build Redis key and set `setFilter`
            char key[512];
            snprintf(key, sizeof(key), "%s_%s_object_setfilter_val",
                     OBJECT_SET_FILTER_DOCUMENT, attrib_list);
            node->setFilter = get_redis_key(key);

           //write_log(logger,"setFilter= %d\n", node->setFilter);
        }
    }
}

// // %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
// // Swap function for generating permutations
void swap(ResultTuple *a, ResultTuple *b)
{
    ResultTuple temp = *a;
    *a = *b;
    *b = temp;
}

// // Recursive permutation function
void permute(ResultTuple *result_tuples, int start, int count, ResultTuple *min_result_tuple, int *is_first) {
    //write_log(logger, "Tuples to permute");
    print_result_tuple(result_tuples);
    if (start == count - 1)
    {
        // Calculate the filter ratio for the current permutation
        ResultTuple result = calculate_filter_ratio_from_node_branches_traversal(result_tuples, 0, count);
        
        // Update min_result_tuple if this permutation yields a smaller filter ratio
        if (*is_first || (result.expand_rate * result.filter_cost < min_result_tuple->expand_rate * min_result_tuple->filter_cost)) {
            *min_result_tuple = result;
            *is_first = 0;
        }
    }
    else
    {
        for (int i = start+1; i < count; i++) {
            swap(&result_tuples[start], &result_tuples[i]);
            permute(result_tuples, start + 1, count, min_result_tuple, is_first);
            swap(&result_tuples[start], &result_tuples[i]); // Backtrack
        }
    }
}

// // Helper function to modify path field based on conditions in C
void modify_path_field(ResultTuple *result, const ResultTuple *next_result) {
    result->path_field[0].filter_cost = result->filter_cost + result->occurrences_expand * next_result->expand_rate * next_result->filter_cost;
}

// // Recursive function to calculate filter ratio from node branches traversal
ResultTuple calculate_filter_ratio_from_node_branches_traversal(ResultTuple *result_tuples, int start_index, int length) {
    if (length == 1) {
        return result_tuples[start_index];
    } else {
        ResultTuple result_tuple = result_tuples[start_index];
        ResultTuple next_result_tuple = calculate_filter_ratio_from_node_branches_traversal(result_tuples, start_index + 1, length - 1);

       //write_log(logger,"Combination process of (result_tuple, next_result_tuple):");
       //write_log(logger, "Tuples to combine");


       //write_log(logger, "tuple 0: (%f, %f, %f, [", result_tuple.expand_rate, result_tuple.filter_cost, result_tuple.occurrences_expand);
        print_Path_element_array(result_tuple.path_field, MAX_PATH_LENGTH);
       //write_log(logger, "])");
       //write_log(logger, "tuple 1: (%f, %f, %f, [", next_result_tuple.expand_rate, next_result_tuple.filter_cost, next_result_tuple.occurrences_expand);
        print_Path_element_array(next_result_tuple.path_field, MAX_PATH_LENGTH);
       //write_log(logger, "])");

        // Here you would ideally have a print function for ResultTuple
        modify_path_field(&result_tuple, &next_result_tuple);

        // Update values based on recursive combination
        result_tuple.path_field[0].filter_cost += result_tuple.occurrences_expand * next_result_tuple.expand_rate * next_result_tuple.filter_cost;
        result_tuple.filter_cost += result_tuple.occurrences_expand * next_result_tuple.expand_rate * next_result_tuple.filter_cost;
        result_tuple.occurrences_expand *= next_result_tuple.expand_rate * next_result_tuple.occurrences_expand;

        Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));

        prepend_path_element_array(next_result_tuple.path_field, temp_path, MAX_PATH_LENGTH);
        prepend_path_element_array(result_tuple.path_field, temp_path, MAX_PATH_LENGTH);
        // prepend_path_element_array(result_tuple.path_field, next_result_tuple.path_field, MAX_PATH_LENGTH);

        return (ResultTuple){result_tuple.expand_rate, result_tuple.filter_cost, result_tuple.occurrences_expand, temp_path};
    }
}

// // Function to find the minimal filter ratio across all permutations
ResultTuple calculate_minimal_filter_ratio_from_node_branches_traversal_permutations(ResultTuple *result_tuples, int count) {
    ResultTuple min_result_tuple;
    int is_first = 1; // Flag to check if this is the first permutation

    // Generate all permutations and calculate minimal filter ratio
    permute(result_tuples, 0, count, &min_result_tuple, &is_first);

    return min_result_tuple;
}

// //////////////////////////////



// // Function to print a ResultTuple for debugging
// void print_result_tuple(ResultTuple *tuple) {
//    //write_log(logger,"Result Tuple: (%d, %d, %d, [", tuple->expand_rate, tuple->filter_cost, tuple->occurrences_expand);
//     //print_Path_element_array(tuple->path_field, MAX_ATTRIBUTE_LENGTH);
//    //write_log(logger,"])");
// }

void print_filter_result_tuple(FilterResult *tuple)
{
   //write_log(logger, "Result Tuple: (%f, %f, [", tuple->filter_cost, tuple->occurrences_expand);
    print_Path_element_array(tuple->path, MAX_PATH_LENGTH);
   //write_log(logger, "])");
}

void print_result_tuple(ResultTuple *tuple)
{  
    while(tuple->path_field!=NULL){
        //write_log(logger, "Result Tuple: (%f, %f, %f, [", tuple->expand_rate, tuple->filter_cost, tuple->occurrences_expand);
        print_Path_element_array(tuple->path_field, MAX_PATH_LENGTH);
        //write_log(logger, "])");
        tuple++;
    }
    
}

// // Function to merge two arrays of Path_element
// // Function to prepend an element to the static array
void prepend_element(Path_element new_element, Path_element array[], int max_size) {
    // Find the first NULL position in the array to determine if we can add an element
    int i;
    for (i = 0; i < max_size; i++) {
    //    //write_log(logger, "Check node is null: %p", array->node);

        if (array[i].node == NULL) {  // Check if the node_name is NULL
            break; // Found an available slot
        }
    }

    // If we found an available slot, shift elements and prepend
    if (i < max_size) {
        // Shift existing elements to the right to make space for the new element
        for (int j = i; j > 0; j--) {
            array[j] = array[j - 1]; // Move each element to the right
        }
        // Add the new element at the beginning of the array
        array[0] = new_element;
    } else {
       //write_log(logger,"Array is full, cannot prepend element.");
    }
}

void prepend_path_element_array(Path_element* new_element_array, Path_element array[], int max_size)
{
    // Find the first NULL position in the array to determine if we can add an element
    int i;
    for (i = 0; i < max_size; i++)
    {
    //    //write_log(logger, "Check node is null: %p", array[i].node);

        if (array[i].node == NULL)
        {          // Check if the node_name is NULL
            break; // Found an available slot
        }
    }

    int k;
    for (k = 0; k < max_size; k++)
    {
       //write_log(logger, "Check node is null: %p", new_element_array[k].node);

        if (new_element_array[k].node == NULL)
        {          // Check if the node_name is NULL
            break; // Found an available slot
        }
    }

    // If we found an available slot, shift elements and prepend
    if (i-1+k < max_size)
    {
        // Shift existing elements to the right to make space for the new element
        for (int j = i + k-1; j >= k; j--)
        {
            array[j] = array[j - k]; // Move each element to the right
        }
        // Add the new array elements at the beginning of the array
        for (int l = 0; l < k ; l++)
        {
            array[l] = new_element_array[l]; 
        }
    }
    else
    {
       //write_log(logger, "Array is full, cannot prepend elements.");
    }
}

void print_Path_element_array(Path_element array[], int max_size) {
   write_log(logger,"[");
    int first = 1;

    for (int i = 0; i < max_size; i++) {
        // write_log(logger, "path node name: %s", array[i].previous_node);

        if (array[i].node != NULL)
        {
            if (!first) {
                write_log(logger, ",{%s, %s, %s, %s, %s, %d}", array[i].node->name, array[i].previous_node != NULL ? array[i].previous_node->name : "None", array[i].predicate != NULL ? array[i].predicate : "None", array[i].isChild ? "true" : "false", array[i].hasChild ? "true" : "false", array[i].filter_cost);
            } else{
                write_log(logger, "{%s, %s, %s, %s, %s, %d}", array[i].node->name, array[i].previous_node != NULL ? array[i].previous_node->name : "None", array[i].predicate != NULL ? array[i].predicate : "None", array[i].isChild ? "true" : "false", array[i].hasChild ? "true" : "false", array[i].filter_cost);
            }
            first = 0;
        } else{
            break;
        }
        write_log(logger, "next->");
    }
   write_log(logger,"]");
}


// // Function to calculate min filter cost through graph traversal
FilterResult graph_traversal_to_calculate_min_filter_cost(GraphNode *node, GraphNode *previous_node, char *link_predicate, bool asChild) {
    FilterResult result={0};
    int occurrences_count=0;
    float filter_rate = 1.0;
    float expand_rate = 1.0;
    ResultTuple *result_tuples = calloc(MAX_NODES, sizeof(ResultTuple));
    int result_count = 0;
    char attrib_list[MAX_REDIS_KEY_LENGTH];
    // int filter_cost_ratio, occurrences_count_expand_ratio;
    // char *path = NULL;

    char redis_key[MAX_REDIS_KEY_LENGTH];
    int dividend = 0, divisor = 0;
    bool success = false;

    // Check for a previous node and logging
    if (previous_node) {
       //write_log(logger, "--------------------------------------------------------------------------------------------------");
       //write_log(logger, "Processing function graph_traversal_to_calculate_min_filter_cost: %s, %s, %s", node->name, previous_node->name, link_predicate);
        // ResultTuple *result_tuples = calloc(MAX_NODES, sizeof(ResultTuple));
        // int result_count = 0;

        if (node->isConstant) {
            // Constant node processing
           //write_log(logger, "Node is Constant");

            if (asChild) {
                // Placeholder for any additional child-specific constant handling
            } else {
               //write_log(logger, "Node is parent");

                if (previous_node->children_count > 0) {
                    snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s_count", 
                             get_redis_key_prefix("WatdivDocument"), node->name, link_predicate);
                    dividend = get_redis_key_value(redis_key);
                    

                    snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                             get_redis_key_prefix("setFilterDocument"), link_predicate, 
                             get_redis_attribute_shortcut("children_joins_cost"), link_predicate);
                    divisor = get_redis_key_value(redis_key);

                   //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                    if (dividend && divisor) {
                        filter_rate = dividend / divisor;
                       //write_log(logger, "Operation: filter_rate = %d / %d", dividend, divisor);
                        success = true;
                    } else {
                        return result; // return unsuccessful if missing values
                    }
                } else {
                    snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s_count", 
                             get_redis_key_prefix("WatdivDocument"), node->name, link_predicate);
                    dividend = get_redis_key_value(redis_key);

                    snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                             get_redis_key_prefix("setFilterDocument"), link_predicate, 
                             get_redis_attribute_shortcut("not_forcibly_subject_type_join_children_joins_cost"), link_predicate);
                    divisor = get_redis_key_value(redis_key);

                   //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                    if (dividend && divisor) {
                        filter_rate = dividend / divisor;
                       //write_log(logger, "Operation: filter_rate = %d / %d", dividend, divisor);
                        success = true;
                    } else {
                        return result; // return unsuccessful if missing values
                    }
                }
            }
           //write_log(logger, "Filter rate: %d", filter_rate);
        } else if (node->children_count > 0) {
           //write_log(logger, "Node is parent");

            filter_rate = 1;
            // Handle attribute list creation and sorting here
        
            char *children_keys[node->children_count];
            for (int j = 0; j < node->children_count; j++) {
                children_keys[j] = node->child_predicates[j];
            }

            // char attrib_list[MAX_ATTRIBUTE_LENGTH] = {0};
            join_sorted_keys(children_keys, node->children_count, attrib_list);
           //write_log(logger, "Attrib list: %s", attrib_list);

            if (asChild) {
               //write_log(logger, "Node is child of precedent");

                snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                         get_redis_key_prefix("setFilterDocument"), attrib_list, 
                         get_redis_attribute_shortcut("parents_joins_cost"), link_predicate);
                dividend = get_redis_key_value(redis_key);
               //write_log(logger, "dividend key=%d", redis_key);

                snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                         get_redis_key_prefix("objectAsAlSoSubjectSetFilterDocument"), link_predicate, 
                         get_redis_attribute_shortcut("parents_joins_cost"), link_predicate);
                divisor = get_redis_key_value(redis_key);
               //write_log(logger, "divisor key=%d", redis_key);

               //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                if (dividend && divisor) {
                    filter_rate = dividend / divisor;
                   //write_log(logger, "Operation: filter_rate = %d / %d", dividend, divisor);
                    success = true;
                } else {
                    return result; // return unsuccessful if missing values
                }
            } else {
               //write_log(logger, "Node is parent of precedent");

                if (node->children_count > 1){
                   //write_log(logger, "Node has more than one child");

                    if(previous_node->children_count > 0) {
                       //write_log(logger, "Node pervious node has children");

                        snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                                get_redis_key_prefix("setFilterDocument"), attrib_list, 
                                get_redis_attribute_shortcut("children_joins_cost"), link_predicate);
                        dividend = get_redis_key_value(redis_key);
                       //write_log(logger, "dividend key=%d", redis_key);

                        snprintf(redis_key, sizeof(redis_key),  "%s_%s:%s:%s", 
                                get_redis_key_prefix("setFilterDocument"), link_predicate, 
                                get_redis_attribute_shortcut("children_joins_cost"), link_predicate);

                       //write_log(logger, "Attrib list: %s", attrib_list);

                       //write_log(logger, "divisor key=%d", redis_key);

                        divisor = get_redis_key_value(redis_key);

                       //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                        if (dividend && divisor) {
                            filter_rate = dividend / divisor;
                           //write_log(logger, "Operation: filter_rate = %d / %d", dividend, divisor);
                            success = true;
                        } else {
                            return result; // return unsuccessful if missing values
                        }
                    } else {
                       //write_log(logger, "Node pervious node has no children");
                        
                        snprintf(redis_key, sizeof(redis_key), "%s_%s:%s:%s",
                                SET_FILTER_DOCUMENT, attrib_list,
                                NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, link_predicate);
                       //write_log(logger, "dividend key=%s", redis_key);
                       //write_log(logger, "Attrib list: %s", attrib_list);

                        dividend = get_redis_key_value(redis_key);


                        snprintf(redis_key, sizeof(redis_key), "%s_%s:%s:%s",
                                SET_FILTER_DOCUMENT, link_predicate,
                                NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST, link_predicate);
                       //write_log(logger, "divisor key=%s", redis_key);

                        divisor = get_redis_key_value(redis_key);

                       //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                        if (dividend && divisor) {
                            filter_rate = dividend / divisor;
                           //write_log(logger, "Operation: filter_rate = %d / %d", dividend, divisor);
                            success = true;
                        } else {
                            return result; // return unsuccessful if missing values
                        }
                    }
                }
            }


            for (int i = 0; i < node->children_count; i++) {
                GraphNode *child_node = node->children[i];
                char *predicate = node->child_predicates[i];
                GraphNode *parents[MAX_NODES];

                // Skip if child_node is the previous node or has no relevant connections
                if ((strcmp(child_node->name, previous_node->name) == 0) ||
                    (child_node->parents_count + child_node->children_count <= 1 && !child_node->isConstant)) {
                    continue;
                }

                int parents_count = 0;

                for (int k = 0; k < child_node->parents_count; k++) {
                    if (strcmp(child_node->parents[k]->name, node->name) != 0) {
                        parents[parents_count++] = child_node->parents[k];
                    }
                }

                if (child_node->isConstant) {
                    char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                    snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s_count", WATDIV_OBJECT_DOCUMENT, child_node->name, predicate);
                    snprintf(divisor_key, sizeof(divisor_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, predicate, PARENTS_JOINS_COST ,predicate);

                    dividend = get_redis_key_value(dividend_key);
                    divisor = get_redis_key_value(divisor_key);

                   //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                    if (dividend && divisor) {
                        filter_rate *= (double) dividend / divisor;
                       //write_log(logger,"Operation: filter_rate *= %d / %d", dividend, divisor);
                        expand_rate = 1.0;
                    } else {
                        return result;
                    }
                } else if (child_node->children_count > 0) {
                    char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                    snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, CHILDREN_JOINS_COST, predicate);
                    snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count",SET_FILTER_DOCUMENT, attrib_list);

                    dividend = get_redis_key_value(dividend_key);
                    divisor = get_redis_key_value(divisor_key);

                   //write_log(logger, "dividend key=%s", dividend_key);

                   //write_log(logger, "divisor key=%s", divisor_key);

                   //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                    if (dividend && divisor) {
                        expand_rate = (double) dividend / divisor;
                       //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                    } else {
                        return result;
                    }

                    // If the child node has parents, calculate expand rate based on a different Redis key
                } else if (parents_count>0) {
                    char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                    snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST,predicate);
                    snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);

                    dividend = get_redis_key_value(dividend_key);
                    divisor = get_redis_key_value(divisor_key);

                   //write_log(logger, "dividend key=%s", dividend_key);

                   //write_log(logger, "divisor key=%s", divisor_key);

                   //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                    if (dividend && divisor) {
                        expand_rate = (double) dividend / divisor;
                       //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                    } else {
                        return result;
                    }
                }

                // Recurse for non-constant child nodes
                if (!child_node->isConstant) {
                   //write_log(logger,">>>>> Child - %s - predicate - %s - expand rate: %f", child_node->name, predicate, expand_rate);
                   //write_log(logger,"****>> function call -> graph_traversal_to_calculate_min_filter_cost +++> child_node: %s, node: %s, predicate: %s, True", child_node->name, node->name, predicate);

                    result = graph_traversal_to_calculate_min_filter_cost(child_node, node, predicate, true);

                   //write_log(logger,"<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> child_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: %s", child_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand, result.path);

                    result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
                }
            }

            for (int i = 0; i < node->parents_count; i++) {
                GraphNode *parent_node = node->parents[i];
                char *predicate = node->parent_predicates[i];

                if (strcmp(parent_node->name, previous_node->name) == 0) continue;

                char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
                snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);

                dividend = get_redis_key_value(dividend_key);
                divisor = get_redis_key_value(divisor_key);

               //write_log(logger, "dividend key=%s", dividend_key);

               //write_log(logger, "divisor key=%s", divisor_key);

               //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                if (dividend && divisor) {
                    expand_rate = (double) dividend / divisor;
                   //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                } else {
                    return result;
                }

                result = graph_traversal_to_calculate_min_filter_cost(parent_node, node, predicate, false);

                   //write_log(logger, "<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> parent_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: %s", parent_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand, result.path);

                // Store result tuple
                    result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
            }
        } else{
            // Sort and concatenate parents to create attrib_list equivalent
            //write_log(logger, "Node is child with multiple parents:");

            char *parent_keys[node->parents_count];
            for (int j = 0; j < node->parents_count; j++) {
                parent_keys[j] = node->parent_predicates[j];
            }

            // char attrib_list[MAX_ATTRIBUTE_LENGTH] = {0};
            join_sorted_keys(parent_keys, node->parents_count, attrib_list);

            snprintf(redis_key, sizeof(redis_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, link_predicate);
            dividend = get_redis_key_value(redis_key);

           //write_log(logger, "dividend key=%d", redis_key);

            snprintf(redis_key, sizeof(redis_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, link_predicate, PARENTS_JOINS_COST, link_predicate);
            divisor = get_redis_key_value(redis_key);

           //write_log(logger, "divisor key=%d", redis_key);


           //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

            if (dividend && divisor) {
                double filter_rate = dividend / divisor;
               //write_log(logger,"Operation: filter_rate = %d / %d", dividend, divisor);
               //write_log(logger,">>>>> Filter rate: %f", filter_rate);
            } else {
               //write_log(logger,"No filter rate calculation due to missing values.");
                return result;
            }

            for (int i = 0; i < node->parents_count; i++) {
                char *predicate = node->parent_predicates[i];
                GraphNode *parent_node = node->parents[i];

                if (strcmp(node->parents[i]->name, previous_node->name) == 0) {
                    continue;
                }

                char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                // Calculate expand rate
                snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
                snprintf(divisor_key, sizeof(divisor_key), "%s_%s_object_setfilter_occurrences_count", OBJECT_SET_FILTER_DOCUMENT, attrib_list);

                dividend = get_redis_key_value(dividend_key);
                divisor = get_redis_key_value(divisor_key);

               //write_log(logger, "dividend key=%s", dividend_key);

               //write_log(logger, "divisor key=%s", divisor_key);

               //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                if (dividend && divisor) {
                    double expand_rate = dividend / divisor;
                   //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                   //write_log(logger,">>>>> Parent - %s - predicate - %s - expand rate: %f", parent_node->name, predicate, expand_rate);
                } else {
                   //write_log(logger,"No expand rate calculation due to missing values.");
                    return result;
                }

                result = graph_traversal_to_calculate_min_filter_cost(parent_node, node, predicate, false);

               //write_log(logger,"<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> parent_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: %s", parent_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand, result.path);
                print_Path_element_array(result.path, MAX_PATH_LENGTH);
                

                // Store result tuple
                result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
            }
        }
           //write_log(logger,"--------------------------------------------------------------------------------------------------");

        if (result_count == 0) {
           //write_log(logger, "result_count=0");

           //write_log(logger,"1, %f, [(%s, %s, %s, %d, %d, 1)]",filter_rate, node->name, previous_node->name, link_predicate, asChild, node->children_count>0);
            Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));
            *temp_path = (Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, 1};

            return (FilterResult){1,filter_rate,temp_path};
        } else if (result_count == 1) {
           //write_log(logger, "result_count=1");

            double filter_ratio = 1 + filter_rate * result_tuples[0].expand_rate * result_tuples[0].filter_cost;
           //write_log(logger,"%f, %f * %f * %f, ", filter_ratio, filter_rate, result_tuples[0].expand_rate, result_tuples[0].filter_cost);

           Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));

           prepend_path_element_array(result_tuples[0].path_field, temp_path, MAX_PATH_LENGTH);
           prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, temp_path, MAX_PATH_LENGTH);

        //    prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, result_tuples[0].path_field, MAX_PATH_LENGTH);

           //write_log(logger, "%f, %f, ",filter_ratio, filter_rate * result_tuples[0].expand_rate * result_tuples[0].occurrences_expand);

            print_Path_element_array(temp_path, MAX_PATH_LENGTH);

            return (FilterResult)
            {
                filter_ratio, filter_rate *result_tuples[0].expand_rate *result_tuples[0].occurrences_expand, temp_path
            };
        } else {
           //write_log(logger, "result_count>1");

            // Use function to get result tuple with minimal filter ratio
            ResultTuple result_tuple = calculate_minimal_filter_ratio_from_node_branches_traversal_permutations(result_tuples, result_count);
            double filter_ratio = 1 + filter_rate * result_tuple.expand_rate * result_tuple.filter_cost;
           //write_log(logger,"filter_ratio = 1 + %f * %f * %f ", filter_rate, result_tuple.expand_rate, result_tuple.filter_cost);


            // prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count>0, filter_ratio},result_tuple.path_field, MAX_PATH_LENGTH);

            Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));

            prepend_path_element_array(result_tuple.path_field, temp_path, MAX_PATH_LENGTH);
            prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, temp_path, MAX_PATH_LENGTH);

            //write_log(logger, "%f, %f, ", filter_ratio, filter_rate * result_tuple.expand_rate * result_tuple.occurrences_expand);

            print_Path_element_array(temp_path, MAX_PATH_LENGTH);

            return (FilterResult){filter_ratio, filter_rate * result_tuple.expand_rate * result_tuple.occurrences_expand, temp_path};
        }
    } else{

        if (node->isConstant) {
           //write_log(logger,"------------------------ First node --------------------------------------------------------------------------");
           //write_log(logger, "Node is Constant");

            occurrences_count = 1;
            if (node->isSubject)
            {
               //write_log(logger, "Node is Subject");
                // Subject: get the first predicate and linked node from children
                // snprintf(attrib_list, sizeof(attrib_list), "%s", node->child_predicates[0]);

                // attrib_list = node->child_predicates[0];
               //write_log(logger,">>>>>> Occurrence count: %d", occurrences_count);

                GraphNode *linked_child_node = node->children[0];
                char *predicate = node->child_predicates[0];

                // If child_node has more than one parent or child, calculate expand_rate
                if ((linked_child_node->parents_count + linked_child_node->children_count) > 1) {
                    snprintf(redis_key, sizeof(redis_key), "%s_%s:%s_count", WATDIV_DOCUMENT, node->name, predicate);
                    dividend = get_redis_key_value(redis_key);
                    int divisor = occurrences_count;

                   //write_log(logger, "dividend key=%s", redis_key);

                   //write_log(logger, "divisor key=%s", "");

                    if (dividend && divisor) {
                        expand_rate = dividend / divisor;
                       //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                    } else {
                       //write_log(logger,"Error: Invalid dividend or divisor");
                        return result;
                    }
                    
                   //write_log(logger,">>>>>> Child: %s - predicate: %s - expand rate: %d", linked_child_node->name, predicate, expand_rate);

                   //write_log(logger,"****>> function call-> graph_traversal_to_calculate_min_filter_cost -> child_node: %s, node: %s, predicate: %s, isSubject: true",linked_child_node->name, node->name, predicate);

                    result= graph_traversal_to_calculate_min_filter_cost(linked_child_node, node, predicate, true);

                    if (!result.filter_cost) {
                       //write_log(logger,"Error: Invalid filter_cost_ratio");
                        return result;
                    }

                   //write_log(logger,"<**** function return-> graph_traversal_to_calculate_min_filter_cost: -> child_node: %s, node: %s, predicate: %s, isSubject: true  <---- filter_cost_ratio: %d, occurrences_count_expand_ratio: %d, path: ",linked_child_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand);

                    print_Path_element_array(result.path, MAX_PATH_LENGTH);

                    // Assuming we would store this result in some array or structure
                    result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
                }
            }
            else
            {
               //write_log(logger, "Node is Object");
                // Non-Subject case: get the first predicate and linked node from parents
                // `
                // snprintf(attrib_list, sizeof(attrib_list), "%s", node->parent_predicates[0]);

               //write_log(logger,">>>>>> Occurrence count: %d", occurrences_count);

                GraphNode *linked_parent_node = node->parents[0];
                char *predicate = node->parent_predicates[0];

                // char *predicate = attrib_list;

                snprintf(redis_key, sizeof(redis_key), "%s_%s:%s_count", WATDIV_OBJECT_DOCUMENT, node->name, predicate);
                dividend = get_redis_key_value(redis_key);

               //write_log(logger, "dividend key=%d", redis_key);

               //write_log(logger, "divisor key=%d", "");

                int divisor = occurrences_count;

                if (dividend && divisor) {
                    expand_rate = dividend / divisor;
                   //write_log(logger, "Operation: expand_rate = %d / %d=%f", dividend, divisor, expand_rate);
                } else {
                   //write_log(logger,"Error: Invalid dividend or divisor");
                    return result;
                }

               //write_log(logger,">>>>>> Parent: %s - predicate: %s - expand rate: %f", linked_parent_node->name, predicate, expand_rate);

               //write_log(logger,"****>> function call-> graph_traversal_to_calculate_min_filter_cost -> parent_node: %s, node: %s, predicate: %s, isSubject: false",linked_parent_node->name, node->name, predicate);

                result =graph_traversal_to_calculate_min_filter_cost(linked_parent_node, node, predicate, false);
                
                if (!result.filter_cost) {
                   //write_log(logger,"Error: Invalid filter_cost_ratio");
                    return result;
                }

               //write_log(logger,"<**** function return-> graph_traversal_to_calculate_min_filter_cost: -> parent_node: %s, node: %s, predicate: %s, isSubject: false  <---- filter_cost_ratio: %d, occurrences_count_expand_ratio: %d, path:", linked_parent_node->name, node->name, predicate, result.filter_cost, result.filter_cost);
                print_Path_element_array(result.path, MAX_PATH_LENGTH);

                    // Store this result as well
                result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
            }
        } else if (node->children_count > 0) {
           //write_log(logger,"------------------------ First node --------------------------------------------------------------------------");
           //write_log(logger, "Node has Children.");

            // ResultTuple result_tuples[MAX_NODES];
            
            // Handle attribute list creation and sorting here
            char *children_keys[node->children_count];
            for (int j = 0; j < node->children_count; j++) {
                children_keys[j] = node->child_predicates[j];
            }

            // char attrib_list[MAX_ATTRIBUTE_LENGTH] = {0};
            join_sorted_keys(children_keys, node->children_count, attrib_list);

           //write_log(logger,"attrib_list: %s", attrib_list);

            // Retrieve occurrence count
            char key_occurrences[256];
            snprintf(key_occurrences, sizeof(key_occurrences), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);
            occurrences_count = get_redis_key_value(key_occurrences);

            if (occurrences_count == 0) {
               //write_log(logger,"Occurrence count is zero.");
                return result;
            }
           //write_log(logger,">>>> Occurrence count : %d", occurrences_count);

           //write_log(logger, "Look for children nodes:");

            for (int i = 0; i < node->children_count; i++) {
                GraphNode *child_node = node->children[i];
                GraphNode* parents[20];
                char *predicate = node->child_predicates[i];

               //write_log(logger, "Child node: %s", child_node->name);
               //write_log(logger, "Child predicate: %s", predicate);

                bool has_multiple_relations = (child_node->parents_count + child_node->children_count > 1) || child_node->isConstant;
                if (has_multiple_relations) {
                   //write_log(logger, "Child node is a join node");

                    int expand_rate = 1;

                    int parents_count = 0;

                    for (int k = 0; k < child_node->parents_count; k++) {
                        if (strcmp(child_node->parents[k]->name, node->name) != 0) {
                            parents[parents_count++] = child_node->parents[k];
                        }
                    }

                    if (child_node->isConstant) {
                       //write_log(logger, "Child node is constant node");

                        char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                        snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s_count", WATDIV_OBJECT_DOCUMENT, child_node->name, predicate);
                        snprintf(divisor_key, sizeof(divisor_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, predicate, PARENTS_JOINS_COST ,predicate);

                        dividend = get_redis_key_value(dividend_key);
                        divisor = get_redis_key_value(divisor_key);

                       //write_log(logger, "dividend key=%s", dividend_key);

                       //write_log(logger, "divisor key=%s", divisor_key);

                       //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                        if (dividend && divisor) {
                            filter_rate *= (double) dividend / divisor;
                           //write_log(logger,"Operation: filter_rate *= %d / %d", dividend, divisor);
                            expand_rate = 1.0;
                        } else {
                            return result;
                        }
                    } else if (child_node->children_count > 0) {
                       //write_log(logger, "Child node is subject node");

                        char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                        snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, CHILDREN_JOINS_COST, predicate);
                        snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count",SET_FILTER_DOCUMENT, attrib_list);

                        dividend = get_redis_key_value(dividend_key);
                        divisor = get_redis_key_value(divisor_key);

                       //write_log(logger, "dividend key=%s", dividend_key);

                       //write_log(logger, "divisor key=%s", divisor_key);

                       //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                        if (dividend && divisor) {
                            expand_rate = (double) dividend / divisor;
                           //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                        } else {
                            return result;
                        }
                    } else if (parents_count>0) {
                       //write_log(logger, "Child node is object node with more than two parents.");

                        char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                        snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, NOT_FORCIBLY_SUBJECT_TYPE_JOIN_CHILDREN_JOINS_COST,predicate);
                        snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);

                        dividend = get_redis_key_value(dividend_key);
                        divisor = get_redis_key_value(divisor_key);

                       //write_log(logger, "dividend key=%s", dividend_key);

                       //write_log(logger, "divisor key=%s", divisor_key);

                       //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                        if (dividend && divisor) {
                            expand_rate = (double) dividend / divisor;
                           //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                        } else {
                            return result;
                        }
                    }

                   // Recurse for non-constant child nodes
                    if (!child_node->isConstant) {
                       //write_log(logger,">>>>> Child - %s - predicate - %s - expand rate: %f", child_node->name, predicate, expand_rate);
                       //write_log(logger,"****>> function call -> graph_traversal_to_calculate_min_filter_cost +++> child_node: %s, node: %s, predicate: %s, True", child_node->name, node->name, predicate);

                        result = graph_traversal_to_calculate_min_filter_cost(child_node, node, predicate, true);

                        if (!result.filter_cost) {
                            //write_log(logger,"Error: Invalid filter_cost_ratio");
                            return result;
                        }
                       //write_log(logger,"<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> child_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: %s",child_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand, result.path);

                        // Store result tuple
                        result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
                    }
                }
            }

           //write_log(logger, "Look for parent nodes:");

            // Parent node iteration
            for (int i = 0; i < node->parents_count; i++) {
                GraphNode *parent_node = node->parents[i];
                char *predicate = node->parent_predicates[i];

               //write_log(logger, "Parent node: %s", parent_node->name);
               //write_log(logger, "Parent predicate: %s", predicate);

                char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
                snprintf(divisor_key, sizeof(divisor_key), "%s_%s_setfilter_occurrences_count", SET_FILTER_DOCUMENT, attrib_list);

                dividend = get_redis_key_value(dividend_key);
                divisor = get_redis_key_value(divisor_key);

               //write_log(logger, "dividend key=%s", dividend_key);

               //write_log(logger, "divisor key=%s", divisor_key);

               //write_log(logger, "dividend=%d  divisor=%d", dividend, divisor);

                if (dividend && divisor) {
                    expand_rate = (double) dividend / divisor;
                   //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                } else {
                    return result;
                }

                result = graph_traversal_to_calculate_min_filter_cost(parent_node, node, predicate, false);
                
                if (!result.filter_cost) {
                   //write_log(logger,"Error: Invalid filter_cost_ratio");
                    return result;
                }
               //write_log(logger,"<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> parent_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: ",parent_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand);
                
               
               print_Path_element_array(result.path, MAX_PATH_LENGTH);

                    // Store result tuple
                result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
               //write_log(logger, "Test test print tuple: %f %f %f", result_tuples[result_count - 1].expand_rate, result_tuples[result_count - 1].filter_cost, result_tuples[result_count - 1].occurrences_expand);
            }
           //write_log(logger, "End traversal of node: %s", node->name);
        } else {
           //write_log(logger, "Node has more than two parents.");

            // char attrib_list[MAX_PATH_LENGTH] = "";
            // for (int i = 0; i < node->parents_count; i++) {
            //     strcat(attrib_list, node->parent_predicates[i]);
            //     if (i < node->parents_count - 1) strcat(attrib_list, "_");
            // }
            char *parent_keys[node->parents_count];
            for (int j = 0; j < node->parents_count; j++)
            {
                parent_keys[j] = node->parent_predicates[j];
            }
            join_sorted_keys(parent_keys, node->parents_count, attrib_list);

            // Redis lookup for occurrences count
            char occurrences_count_key[MAX_KEY_LENGTH];
            snprintf(occurrences_count_key, sizeof(occurrences_count_key), "%s_%s_object_setfilter_occurrences_count", OBJECT_SET_FILTER_DOCUMENT, attrib_list);
            occurrences_count = get_redis_key_value(occurrences_count_key);
           //write_log(logger, "occurence count key=%s", occurrences_count_key);

           //write_log(logger,">>>>> Occurrence count: %d", occurrences_count);

            if (occurrences_count <= 0) return (FilterResult){0};

            for (int i = 0; i < node->parents_count; i++) {
                char *predicate = node->parent_predicates[i];
                GraphNode *parent_node = node->parents[i];

                char dividend_key[MAX_REDIS_KEY_LENGTH], divisor_key[MAX_REDIS_KEY_LENGTH];
                // Calculate expand rate
                snprintf(dividend_key, sizeof(dividend_key), "%s_%s:%s:%s", OBJECT_SET_FILTER_DOCUMENT, attrib_list, PARENTS_JOINS_COST, predicate);
                snprintf(divisor_key, sizeof(divisor_key), "%s_%s_object_setfilter_occurrences_count", OBJECT_SET_FILTER_DOCUMENT, attrib_list);

                dividend = get_redis_key_value(dividend_key);
                divisor = get_redis_key_value(divisor_key);

               //write_log(logger, "dividend key=%s", dividend_key);
               //write_log(logger, "divisor key=%s", divisor_key);

                if (dividend && divisor) {
                    double expand_rate = dividend / divisor;
                   //write_log(logger,"Operation: expand_rate = %d / %d", dividend, divisor);
                   //write_log(logger,">>>>> Parent - %s - predicate - %s - expand rate: %f", parent_node->name, predicate, expand_rate);
                } else {
                   //write_log(logger,"No expand rate calculation due to missing values.");
                    return result;
                };

                result = graph_traversal_to_calculate_min_filter_cost(parent_node, node, predicate, false);
                
                if (!result.filter_cost) {
                   //write_log(logger,"Error: Invalid filter_cost_ratio");
                    return result;
                }
               //write_log(logger, "<**** function return -> graph_traversal_to_calculate_min_filter_cost +++> parent_node: %s, node: %s, predicate: %s, True  <---- filter_cost_ratio: %f, occurrences_count_expand_ratio: %f, path: %s",parent_node->name, node->name, predicate, result.filter_cost, result.occurrences_expand, result.path);
                print_Path_element_array(result.path, MAX_PATH_LENGTH);
                

                // Store result tuple
                result_tuples[result_count++] = (ResultTuple){expand_rate, result.filter_cost, result.occurrences_expand, result.path};
               //write_log(logger, "Test test print tuple: %f %f %f", result_tuples[result_count - 1].expand_rate, result_tuples[result_count - 1].filter_cost, result_tuples[result_count - 1].occurrences_expand);
            }
        }

        // #################################
       //write_log(logger, "Process FilterResult");

        if (result_count == 0) {
           //write_log(logger, "result_count=0");

           //write_log(logger,"%d/3, %d*%f, [(node: %s, None, None, None, %d, 0)]", occurrences_count, occurrences_count, filter_rate, node->name, node->children_count>0);

            Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));
            *temp_path = (Path_element){node, NULL, NULL, 0, node->children_count > 0, 0};

            return (FilterResult){occurrences_count, occurrences_count * filter_rate, temp_path};

        } else if (result_count == 1) {
           //write_log(logger, "result_count=1");

            double filter_ratio = occurrences_count + occurrences_count * filter_rate * result_tuples[0].expand_rate * result_tuples[0].filter_cost;
           //write_log(logger,"%f, %f * %f * %f * %f, ", filter_ratio, occurrences_count, filter_rate, result_tuples[0].expand_rate, result_tuples[0].occurrences_expand);

           //write_log(logger, "Test print tuple: %f %f %f", result_tuples[0].expand_rate, result_tuples[0].filter_cost, result_tuples[0].occurrences_expand);
            print_Path_element_array(result_tuples[0].path_field, MAX_PATH_LENGTH);

            Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));

            prepend_path_element_array(result_tuples[0].path_field, temp_path, MAX_PATH_LENGTH);
            prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, temp_path, MAX_PATH_LENGTH);
            // prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, result_tuples[0].path_field, MAX_PATH_LENGTH);

            //write_log(logger, "%f, %f, ",filter_ratio, occurrences_count * filter_rate * result_tuples[0].expand_rate * result_tuples[0].occurrences_expand);

            print_Path_element_array(temp_path, MAX_PATH_LENGTH);

            return (FilterResult){filter_ratio, occurrences_count * filter_rate * result_tuples[0].expand_rate * result_tuples[0].occurrences_expand, temp_path};
        } else {
            //write_log(logger, "result_count>1");

            //write_log(logger,"Check minimal path from branch combination for %s", node->name);

            //write_log(logger, "Tuples to combine");

            for (int i = 0; i < result_count;i++){
                //write_log(logger, "tuple %d: (%f, %f, %f, [", result_tuples[i].expand_rate, result_tuples[i].filter_cost, result_tuples[i].occurrences_expand);
                print_Path_element_array(result_tuples[i].path_field, MAX_PATH_LENGTH);
                //write_log(logger,"])");
            }

            ResultTuple minimal_tuple = calculate_minimal_filter_ratio_from_node_branches_traversal_permutations(result_tuples, result_count);


            double filter_ratio = occurrences_count + occurrences_count * filter_rate * minimal_tuple.expand_rate * minimal_tuple.filter_cost;
            //write_log(logger,"filter_ratio = %f + %f * %f * %f ", occurrences_count,occurrences_count, filter_rate, minimal_tuple.expand_rate, minimal_tuple.filter_cost);

            // prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, minimal_tuple.path_field, MAX_PATH_LENGTH);

            Path_element *temp_path = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));

            prepend_path_element_array(minimal_tuple.path_field, temp_path, MAX_PATH_LENGTH);
            prepend_element((Path_element){node, previous_node, link_predicate, asChild, node->children_count > 0, filter_ratio}, temp_path, MAX_PATH_LENGTH);

            //write_log(logger, "%f, %f, ", filter_ratio, occurrences_count * filter_rate * minimal_tuple.expand_rate * minimal_tuple.filter_cost);

            print_Path_element_array(temp_path, MAX_PATH_LENGTH);

            return (FilterResult){filter_ratio, occurrences_count * filter_rate * minimal_tuple.expand_rate * minimal_tuple.occurrences_expand, temp_path};

        }
    }

}

// // Function to start graph traversal to calculate minimum filter cost
bool start_graph_traversal_to_calculate_min_filter_cost(Graph *graph) {
   //write_log(logger,"Calculate filter cost:");
    for (int i = 0; i < graph->nodes_count; i++) {
        GraphNode *node = graph->nodes[i];
        if (node->isSubject || (!node->isSubject && node->parents_count > 1) || node->isConstant) {
           //write_log(logger,"#######################################################################################");
           //write_log(logger,"start node: %s", node->name);
            node->min_filter_cost_path = graph_traversal_to_calculate_min_filter_cost(node, NULL, NULL,false);
            if (node->min_filter_cost_path.filter_cost == 0) {
                return false;
            }
           //write_log(logger,"#######################################################################################");
        }
    }
    return true;
}



// // Function to select node with minimum filter cost path
Path_element* select_min_filter_cost_path(Graph *graph) {
    GraphNode *node_with_min_join = NULL;
   //write_log(logger,"######>>>> Review of candidates paths:");
    
    for (int i = 0; i < graph->nodes_count; i++) {
        GraphNode *node = graph->nodes[i];
        
        if (node->isSubject || (!node->isSubject && node->parents_count > 1) || node->isConstant) {
           //write_log(logger,"node to compare: %s", node->name);
           //write_log(logger,"min_filter_cost_path:");
            print_Path_element_array(node->min_filter_cost_path.path, MAX_PATH_LENGTH);

            if (node_with_min_join == NULL)
            {
                node_with_min_join = node;
               //write_log(logger,"node_with_min_join new value: %s", node_with_min_join->name);
               //write_log(logger,"min_filter_cost: %f", node_with_min_join->min_filter_cost_path.filter_cost);
            }
            else
            {
                if (node->min_filter_cost_path.filter_cost < node_with_min_join->min_filter_cost_path.filter_cost) {
                    node_with_min_join = node;
                   //write_log(logger,"node_with_min_join new value: %s", node_with_min_join->name);
                   //write_log(logger,"min_filter_cost_path:");
                    print_Path_element_array(node_with_min_join->min_filter_cost_path.path, MAX_PATH_LENGTH);
                }
            }
        }
    }

    for (int i = 0; i < graph->nodes_count; i++) {
        GraphNode *node = graph->nodes[i];
        if (node->isSubject || (!node->isSubject && node->parents_count > 1) || node->isConstant) {
           //write_log(logger,"------------------------------------------------------------");
           //write_log(logger,"node: %s", node->name);
            // print_filter_result_tuple(&node->min_filter_cost_path);
        }
    }
    
   //write_log(logger,"######>>>> End review of candidates paths.");

    if (node_with_min_join != NULL) {
       //write_log(logger,"Selected min path:");
        // print_filter_result_tuple(&node_with_min_join->min_filter_cost_path);

            return node_with_min_join->min_filter_cost_path.path;
    } else {
        for (int i = 0; i < graph->nodes_count; i++) {
            GraphNode *node = graph->nodes[i];
            if (node->isSubject) {
               //write_log(logger,"Selected min path:");
               //write_log(logger,"[(%s, NULL, NULL, NULL, %d, 0)]", node->name, node->children_count > 1);
                // You may need to return something more complex, or handle this path differently.
                Path_element *return_val = (Path_element *)calloc(MAX_PATH_LENGTH, sizeof(Path_element));
                *return_val = (Path_element){node, NULL, NULL, 0, node->children_count > 0, 0};

                return return_val;
            }
        }
    }
    return NULL;
}

// Function to extract triples from a SPARQL query using PCRE
int extract_triples_from_sparql(const char *query, Triple *triples, int max_triples)
{
    const char *pattern = "(\\S+)\\s+(\\S+)\\s+(\\S+)\\s+\\.";
    const char *error;
    int erroffset;
    int ovector[30]; // Output vector for substring matches (10 pairs for safety)
    int triples_count = 0;

    // Compile the regex pattern
    pcre *re = pcre_compile(pattern, 0, &error, &erroffset, NULL);
    if (!re)
    {
        fprintf(stderr, "PCRE compilation failed at offset %d: %s", erroffset, error);
        return -1;
    }

    const char *cursor = query;
    int offset = 0;
    int rc;
    int query_length = strlen(query);

    // Loop to find all matches
    while ((rc = pcre_exec(re, NULL, cursor, query_length - offset, 0, 0, ovector, 30)) >= 0 && triples_count < max_triples)
    {
        if (rc < 4)
        {
            fprintf(stderr, "Expected 3 groups, but got less.");
            break;
        }

        // Extract subject
        snprintf(triples[triples_count].subject, ovector[3] - ovector[2] + 1, "%.*s", ovector[3] - ovector[2], cursor + ovector[2]);

        // Extract predicate
        snprintf(triples[triples_count].predicate, ovector[5] - ovector[4] + 1, "%.*s", ovector[5] - ovector[4], cursor + ovector[4]);

        // Extract object
        snprintf(triples[triples_count].object, ovector[7] - ovector[6] + 1, "%.*s", ovector[7] - ovector[6], cursor + ovector[6]);

        triples_count++;

        // Move cursor to the end of the last match to continue searching
        offset += ovector[1];
        cursor += ovector[1];

        // Skip any newline or whitespace after each matched triple
        while (*cursor == '\n' || *cursor == ' ')
        {
            cursor++;
            offset++;
        }
    }

    pcre_free(re); // Free the compiled regex
    return triples_count;
}

// // Function to add a triple to the graph
void add_triple(Graph *graph, const char *subject, char *predicate, const char *object) {
    if (graph->triples_count < MAX_TRIPLES) {
       //write_log(logger, "Triples to convert:");
       //write_log(logger, "%s %s %s", subject, predicate, object);

        const char *subject_val = shorten_uri(subject);
        const char *predicate_val = shorten_uri(predicate);
        const char *object_val = shorten_uri(object);

       //write_log(logger,"Converted triples:");
       //write_log(logger,"%s %s %s", subject_val, predicate_val, object_val);


        strncpy(graph->triples[graph->triples_count].subject, subject_val, MAX_LENGTH);
        strncpy(graph->triples[graph->triples_count].predicate, predicate_val, MAX_LENGTH);
        strncpy(graph->triples[graph->triples_count].object, object_val, MAX_LENGTH);
        graph->triples_count++;

        // Find or add subject node
        GraphNode *subject_node = find_or_add_node(graph, subject_val);
        subject_node->isSubject = true;

        // Find or add object node
        GraphNode *object_node = find_or_add_node(graph, object_val);

        // Link subject to object via the predicate
        add_child(subject_node, predicate_val, object_node);
    }

    
}

// Function to initialize a graph from SPARQL query
Graph* build_graph_from_sparql(const char *query) {
    Graph *graph = malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Failed to allocate memory for graph");
        return NULL;
    }

    graph->triples_count = 0;
    graph->nodes_count = 0;

    // Extract triples from the query and add to the graph
    Triple triples[MAX_TRIPLES];
    int num_triples = extract_triples_from_sparql(query, triples, MAX_TRIPLES);
    if (num_triples < 0) {
        free(graph);
        return NULL;
    }

    for (int i = 0; i < num_triples; i++) {
        add_triple(graph, triples[i].subject, triples[i].predicate, triples[i].object);
    }

   //write_log(logger, "Number of triples: %d", num_triples);
   //write_log(logger, "List of triples");
    for (int i = 0; i < graph->triples_count; i++)
    {
       //write_log(logger, "triple: %s %s %s", graph->triples[i].subject, graph->triples[i].predicate, graph->triples[i].object);
    }

   //write_log(logger, "List of graph nodes");
    for (int i = 0; i < graph->nodes_count; i++)
    {
       write_log(logger, "node: %s", graph->nodes[i]->name);
    }

    // Additional graph processing (e.g., calculating min filter cost)
    // Example:
    // ################################################
    get_redis_stat_data(graph, connect_to_redis());
    if (start_graph_traversal_to_calculate_min_filter_cost(graph)) {
        return graph;
    } else {
        free(graph);
        return NULL;
    }
    // ################################################
    return graph;
}







// // Function to replace all occurrences of `old_substr` with `new_substr` in `str`
char* replace(const char *str, const char *old_substr, const char *new_substr) {
    int i, count = 0;
    int old_len = strlen(old_substr);
    int new_len = strlen(new_substr);

    // Count the number of times old_substr occurs in str
    for (i = 0; str[i] != '\0'; i++) {
        if (strstr(&str[i], old_substr) == &str[i]) {
            count++;
            i += old_len - 1;
        }
    }

    // Allocate memory for the new result string
    char *result = (char *)malloc(i + count * (new_len - old_len) + 1);
    if (result == NULL) {
        fprintf(stderr, "Memory allocation failed");
        exit(1);
    }

    i = 0;
    while (*str) {
        // Check if `old_substr` is found in `str`
        if (strstr(str, old_substr) == str) {
            strcpy(&result[i], new_substr);
            i += new_len;
            str += old_len;
        } else {
            result[i++] = *str++;
        }
    }

    result[i] = '\0';
    return result;
}



char* generate_AQL_from_SPARQL(Graph *graph) {
    Path_element *traversal = select_min_filter_cost_path(graph);
   //write_log(logger,"Traversal path selected.");

    int doc_counter = 1;
    int tab = 0;
    int ident = 0;
    char *query = (char*)malloc(MAX_QUERY_TEXT * 10);
    strcpy(query, "");

    Path_element *node_tuple = traversal;

    int i=0;
    while (node_tuple->node!=NULL) {
        //write_log(logger, "test+++ %s", node_tuple->node);

        //write_log(logger, "test+++ %d", node_tuple->node->isSubject);
        const char *collection = node_tuple->node->isSubject ? "WatdivDocument" : "WatdivObjectDocument";
        const char *doc_type = node_tuple->node->isSubject ? "subject" : "object";

        node_tuple->node->query_text = (QueryText *)malloc(sizeof(QueryText));
        node_tuple->node->query_text->filter_count = 0;
        node_tuple->node->query_text->attribute_loop_count = 0;
        node_tuple->node->query_text->return_element_count = 0;

        // Example for_loop generation
        node_tuple->node->query_text->for_loop = (char*)malloc(MAX_QUERY_TEXT);
        if(node_tuple->previous_node==NULL){
            snprintf(node_tuple->node->query_text->for_loop, MAX_QUERY_TEXT, "FOR doc%d IN %s", doc_counter, collection);

            node_tuple->node->doc_counter=doc_counter;
             // Filters based on constants or attributes
            if (node_tuple->node->isConstant) {
                char *filter = (char*)malloc(MAX_QUERY_TEXT);
                snprintf(filter, MAX_QUERY_TEXT, "FILTER doc%d.%s == '%s'", doc_counter, doc_type, node_tuple->node->name);
                node_tuple->node->query_text->filters[node_tuple->node->query_text->filter_count++] = filter;
            } else {
                char* return_text = (char *)malloc(MAX_QUERY_TEXT);
                snprintf(return_text, MAX_QUERY_TEXT, "'%s' : doc%d.%s", node_tuple->node->name, doc_counter, doc_type);
                node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++] = return_text;

                for (int j = 0; j < node_tuple->node->children_count; j++)
                {
                    GraphNode *child = node_tuple->node->children[j];
                    if (!child->isConstant && child->children_count + child->parents_count == 1) {
                        char *predicate_val = (char *)malloc(MAX_QUERY_TEXT);
                        char* predicate_modif = replace(node_tuple->node->child_predicates[j],":","_");
                        snprintf(predicate_val, MAX_QUERY_TEXT, "FOR doc%d_%s IN doc%d['%s']", doc_counter, predicate_modif, doc_counter, node_tuple->node->child_predicates[j]);

                        node_tuple->node->query_text->attribute_loops[node_tuple->node->query_text->attribute_loop_count++] = predicate_val;

                        char *child_return_text = (char *)malloc(MAX_QUERY_TEXT);
                        snprintf(child_return_text, MAX_QUERY_TEXT, "'%s' : doc%d_%s", child->name, doc_counter, predicate_modif);
                        node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++]=child_return_text;
                       //write_log(logger, "predicate val = %s, child return= %s", predicate_val, child_return_text);
                    }
                }
            }
        } else {
            // Node has a parent
            if (node_tuple->isChild) {
                if (node_tuple->hasChild) {
                    // Case: Node with a parent and children
                    char *for_loop = (char *)malloc(MAX_QUERY_TEXT);

                    const char *second_predicate= get_best_child_predicate(node_tuple->node, NULL);
                    if(second_predicate==NULL){
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate); // Replace "predicate" with actual link
                     } else {
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `pair_%s_%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate, second_predicate); // Replace "predicate" with actual link
               
                     }

                    // snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `%s`",
                    //          doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate); // Replace "predicate" with actual link
                    node_tuple->node->query_text->for_loop = for_loop;

                    char *return_text = (char *)malloc(MAX_QUERY_TEXT);
                    snprintf(return_text, MAX_QUERY_TEXT, "'%s' : doc%d.%s",
                             node_tuple->node->name, doc_counter, doc_type);
                    node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++] = return_text;

                    for (int j = 0; j < node_tuple->node->children_count; j++)
                    {
                        GraphNode *child = node_tuple->node->children[j];
                        if (!child->isConstant && child->children_count + child->parents_count == 1) {
                            char *predicate_val = (char *)malloc(MAX_QUERY_TEXT);
                            char* predicate_modif = replace(node_tuple->node->child_predicates[j],":","_");
                            snprintf(predicate_val, MAX_QUERY_TEXT, "FOR doc%d_%s IN doc%d['%s']", doc_counter, predicate_modif, doc_counter, node_tuple->node->child_predicates[j]);
                            
                            node_tuple->node->query_text->attribute_loops[node_tuple->node->query_text->attribute_loop_count++]=predicate_val;

                            char *child_return_text = (char *)malloc(MAX_QUERY_TEXT);
                            snprintf(child_return_text, MAX_QUERY_TEXT, "'%s' : doc%d_%s", child->name, doc_counter, predicate_modif);
                            node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++]=child_return_text;
                           //write_log(logger, "predicate val = %s, child return= %s", predicate_val, child_return_text);
                        }
                    }
                    node_tuple->node->doc_counter=doc_counter;
                } else {
                    char *for_loop = (char *)malloc(MAX_QUERY_TEXT);
                    // Case: Node with a parent but no children
                    const char *second_predicate= get_best_child_predicate(node_tuple->node, node_tuple->predicate);
                    if(second_predicate==NULL){
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `object_%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate); // Replace "predicate" with actual link
                     } else {
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `pair_object_%s_%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate, second_predicate); // Replace "predicate" with actual link
                     }

                    // snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN OUTBOUND doc%d `%s_%s`",
                    //          doc_counter, doc_counter, node_tuple->previous_node->doc_counter, doc_type, node_tuple->predicate); // Replace "predicate" with actual link
                    node_tuple->node->query_text->for_loop=for_loop;
                    char *return_element = (char *)malloc(MAX_QUERY_TEXT);
                    snprintf(return_element, MAX_QUERY_TEXT, "'%s' : doc%d.%s",
                             node_tuple->node->name, doc_counter, doc_type);
                    node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++] = return_element;
                    node_tuple->node->doc_counter = doc_counter;
                   //write_log(logger, " return element= %s", return_element);
                }
            } else {

                // const char *previous_doc_type_prefix = node_tuple->previous_node->isSubject ? "" : "object_";

                // Case: Node with a parent and children
                char *for_loop = (char *)malloc(MAX_QUERY_TEXT);

                if(node_tuple->previous_node->isSubject){
                    const char *second_predicate= get_best_child_predicate(node_tuple->node, node_tuple->predicate);
                    if(second_predicate==NULL){
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN INBOUND doc%d `%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate); // Replace "predicate" with actual link
                     } else {
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN INBOUND doc%d `pair_%s_%s_inbound`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate, second_predicate); // Replace "predicate" with actual link
               
                     }
                } else {
                    const char *second_predicate= get_best_child_predicate(node_tuple->node, node_tuple->predicate);
                    if(second_predicate==NULL){
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN INBOUND doc%d `object_%s`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate); // Replace "predicate" with actual link
                     } else {
                        snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN INBOUND doc%d `pair_object_%s_%s_inbound`",
                            doc_counter, doc_counter, node_tuple->previous_node->doc_counter, node_tuple->predicate, second_predicate); // Replace "predicate" with actual link
                     }
               
                }
                // snprintf(for_loop, MAX_QUERY_TEXT, "FOR doc%d, doc%d_edge IN INBOUND doc%d `%s%s`",
                //          doc_counter, doc_counter, node_tuple->previous_node->doc_counter, previous_doc_type_prefix, node_tuple->predicate); // Replace "predicate" with actual link
                node_tuple->node->query_text->for_loop = for_loop;

                    // Node with no parent but possibly other relationships
                if (!node_tuple->node->isConstant)
                {
                    // Code block for a non-constant node
                    char *return_text = (char *)malloc(MAX_QUERY_TEXT);
                    snprintf(return_text, MAX_QUERY_TEXT,
                             "'%s' : doc%d.%s", node_tuple->node->name, doc_counter, doc_type);
                    node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++]=return_text;

                        for (int j = 0; j < node_tuple->node->children_count; j++)
                    {
                        //write_log(logger, "node_tuple->node->query_text->attribute_loop_count = %d", node_tuple->node->query_text->attribute_loop_count);

                        GraphNode *child = node_tuple->node->children[j];
                        if (!child->isConstant && child->children_count + child->parents_count == 1) {
                            char *predicate_val = (char *)malloc(MAX_QUERY_TEXT);
                            char* predicate_modif = replace(node_tuple->node->child_predicates[j],":","_");
                            snprintf(predicate_val, MAX_QUERY_TEXT, "FOR doc%d_%s IN doc%d['%s']", doc_counter, predicate_modif, doc_counter, node_tuple->node->child_predicates[j]);
                            
                            node_tuple->node->query_text->attribute_loops[node_tuple->node->query_text->attribute_loop_count++]=predicate_val;

                            char *child_return_text = (char *)malloc(MAX_QUERY_TEXT);
                            snprintf(child_return_text, MAX_QUERY_TEXT, "'%s' : doc%d_%s", child->name, doc_counter, predicate_modif);
                            node_tuple->node->query_text->return_elements[node_tuple->node->query_text->return_element_count++]=child_return_text;
                           //write_log(logger, "predicate val = %s, child return= %s", predicate_val, child_return_text);
                        }
                        node_tuple->node->doc_counter=doc_counter;
                    }
                }
                else
                {
                    // Code block for a constant node
                    char *filter = (char *)malloc(MAX_QUERY_TEXT);
                    snprintf(filter, MAX_QUERY_TEXT,
                             "FILTER doc%d.%s == '%s'", doc_counter, doc_type, node_tuple->node->name);
                    node_tuple->node->query_text->filters[node_tuple->node->query_text->filter_count++] = filter;
                }
            }
        }
    
        // SetFilter conditions
        if (node_tuple->node->setFilter) {
            char *setFilter_attribut = (char *)malloc(MAX_QUERY_TEXT);
            const char *doc_type_prefix = node_tuple->node->isSubject ? "" : "object_";
            // if(((node_tuple->previous_node==NULL || node_tuple->isChild) && node_tuple->hasChild) || (!node_tuple->isChild && node_tuple->node->children_count>1)){
            if(node_tuple->previous_node==NULL || 
                (node_tuple->isChild && node_tuple->hasChild && node_tuple->node->children_count>1) || 
                (node_tuple->isChild && !node_tuple->hasChild && node_tuple->node->parents_count>1) || 
                (!node_tuple->isChild && node_tuple->node->children_count>1)){
                snprintf(setFilter_attribut, MAX_QUERY_TEXT, "list_%ssetFilter", doc_type_prefix);
                char *filter = (char *)malloc(MAX_QUERY_TEXT);
                snprintf(filter, MAX_QUERY_TEXT, "FILTER %d IN doc%d['%s']", node_tuple->node->setFilter, doc_counter, setFilter_attribut);
                node_tuple->node->query_text->filters[node_tuple->node->query_text->filter_count++] = filter;
            }
            
        }

        for (int j = 0; j < node_tuple->node->children_count; j++) {
            GraphNode *child = node_tuple->node->children[j];
            if (child->isConstant && (node_tuple->previous_node==NULL || (node_tuple->previous_node!=NULL && node_tuple->previous_node!=child))) {
               
                char *filter = (char *)malloc(MAX_QUERY_TEXT);
                snprintf(filter, MAX_QUERY_TEXT,
                         "FILTER '%s' IN doc%d['%s']", child->name, doc_counter, node_tuple->node->child_predicates[j]);
                node_tuple->node->query_text->filters[node_tuple->node->query_text->filter_count++]=filter;

                //write_log(logger, "%s %d %s", child->name, doc_counter, node_tuple->node->child_predicates[j]);
                //write_log(logger, "%s %d %s", child->name, doc_counter, node_tuple->node->query_text->filters[node_tuple->node->query_text->filter_count - 1]);

            }
        }

        doc_counter++;
        node_tuple++;
    }

    node_tuple = traversal;
    // Formatting and assembling the final query text with indentation
    while (node_tuple->node != NULL)
    {
        snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "%*s%s\n", 3 * ident, " ", node_tuple->node->query_text->for_loop);
        ident++;
        for (int j = 0; j < node_tuple->node->query_text->filter_count; j++) {
            snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "%*s%s\n", 3 * ident, " ", node_tuple->node->query_text->filters[j]);
        }
        node_tuple++;
    }

    node_tuple = traversal;

    // Processing attribute loops
    while (node_tuple->node!=NULL) {
       //write_log(logger, "node_tuple->node->query_text->attribute_loop_count = %d", node_tuple->node->query_text->attribute_loop_count);

        for (int j = 0; j < node_tuple->node->query_text->attribute_loop_count; j++) {
            snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "%*s%s\n", 3 * ident, " ", node_tuple->node->query_text->attribute_loops[j]);
            ident++;
        }
        node_tuple++;
    }

    // Adding RETURN block
    snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "\n%*sRETURN {\n", 3 * ident, " ");
   //write_log(logger, "Length query: %d", (int)strlen(query));

    ident++;
    int first = 1;
    node_tuple = traversal;
    while (node_tuple->node!= NULL)
    {
       //write_log(logger, "Add return for node %s", node_tuple->node->name);
        for (int j = 0; j < node_tuple->node->query_text->return_element_count; j++) {
           //write_log(logger, "Add return  %s", node_tuple->node->query_text->return_elements[j]);

            if (first) {
                snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "%*s%s", 3 * ident, " ", node_tuple->node->query_text->return_elements[j]);
                first = 0;
            } else {
                snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), ",\n%*s%s", 3 * ident, " ", node_tuple->node->query_text->return_elements[j]);
            }
        }
        node_tuple++;
    }

    // Closing RETURN block
    snprintf(query + strlen(query), MAX_QUERY_TEXT * 10 - strlen(query), "\n%*s}", 3 * ident, " ");

   //write_log(logger,"%s", query);

    return query;
}


size_t write_callback(void *ptr, size_t size, size_t nmemb, void *data)
{
    size_t total_size = size * nmemb;
    Response *response = (Response *)data;

    // printf("Received data: %s\n", (char *)ptr);

    // Allocate or expand the buffer to fit new data
    response->data = realloc(response->data, response->size + total_size + 1);
    if (response->data == NULL)
    {
        fprintf(stderr, "Error reallocating memory for response data\n");
        return 0;
    }

    // Copy the new data into the buffer
    memcpy(&(response->data[response->size]), ptr, total_size);
    response->size += total_size;
    response->data[response->size] = '\0'; // Null-terminate the string

    return total_size;
}

// typedef struct
// {
//     char *data;
//     size_t size;
// } Response;

#define BATCH_SIZE 1000 // Define batch size for pagination


int debug_callback(CURL *handle, curl_infotype type, char *data, size_t size, void *userptr)
{
    switch (type)
    {
    case CURLINFO_HEADER_OUT:
        printf("Sent header: %.*s\n", (int)size, data);
        break;
    case CURLINFO_HEADER_IN:
        printf("Received header: %.*s\n", (int)size, data);
        break;
    case CURLINFO_DATA_OUT:
        printf("Sent data: %.*s\n", (int)size, data);
        break;
    case CURLINFO_DATA_IN:
        printf("Received data: %.*s\n", (int)size, data);
        break;
    default:
        break;
    }
    return 0;
}



// ############################

#include "parson.h"  // Include parson

ArangoDBResult *execute_AQL_query(const char *query, char *cursor_id, int ttl_seconds, CURL *curl, CURLcode *res, Response *response)
{
    ArangoDBResult *result = malloc(sizeof(ArangoDBResult));
    result->result_count =0;
    
    char new_url[256];
    snprintf(new_url, sizeof(new_url), "%s", ARANGO_URL);

    // Prepare JSON payload using parson
    char ttl_seconds_str[12];
    snprintf(ttl_seconds_str, sizeof(ttl_seconds_str), "%d", ttl_seconds);

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);

    json_object_set_string(root_object, "query", query);
    // json_object_set_number(root_object, "batchSize", 5000);
    json_object_set_number(root_object, "batchSize", 100000);
    json_object_set_string(root_object, "ttl", ttl_seconds_str);

    char *json_payload = json_serialize_to_string(root_value);

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_HTTPAUTH, (long)CURLAUTH_BASIC);
    curl_easy_setopt(curl, CURLOPT_USERNAME, USER);
    curl_easy_setopt(curl, CURLOPT_PASSWORD, PASS);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_payload);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)response);

    JSON_Value *json_response = NULL;
    JSON_Object *json_obj = NULL;
    const JSON_Value *result_array_val = NULL;
    const JSON_Value *cursor_id_val = NULL;
    const JSON_Value *has_more_val = NULL;
    

    do {
        curl_easy_setopt(curl, CURLOPT_URL, new_url);

        *res = curl_easy_perform(curl);
        if (*res != CURLE_OK) {
            fprintf(stderr, "arango: curl_easy_perform() failed: %s\n", curl_easy_strerror(*res));
            fprintf(stderr, "arango: curl_easy_perform() failed: code %d\n", *res);
            curl_easy_cleanup(curl);
            exit(EXIT_FAILURE);
        } else {
            json_response = json_parse_string(response->data);
            if (json_response == NULL) {
                fprintf(stderr, "JSON parse error\n");
            } else {
                json_obj = json_value_get_object(json_response);
                result_array_val = json_object_get_value(json_obj, "result");
                cursor_id_val = json_object_get_value(json_obj, "id");
                has_more_val = json_object_get_value(json_obj, "hasMore");

                if (result_array_val != NULL && json_value_get_type(result_array_val) == JSONArray) {
                    result->result_count += json_array_get_count(json_value_get_array(result_array_val));
                }

                if (cursor_id_val != NULL && json_value_get_type(cursor_id_val) == JSONString) {
                    const char *new_cursor_id = json_value_get_string(cursor_id_val);
                    snprintf(new_url, sizeof(new_url), "%s/%s", ARANGO_URL, new_cursor_id);
                    cursor_id = strdup(new_cursor_id);  // You may want to free this later
                }

                // Print debug information
                // comment
                // if (has_more_val && json_value_get_type(has_more_val) == JSONBoolean) {
                //     printf("hasmore: %s\n", json_serialize_to_string(has_more_val));
                // } else {
                //     printf("hasmore: UNDEFINED\n");
                // }
                // Comment
                // printf("cursor_id_object: %s\n", json_serialize_to_string(cursor_id_val));

                // Reset response buffer
                json_value_free(json_response);
                free(response->data);
                response->data = malloc(1);
                response->size = 0;
            }
        }
    } while (has_more_val && json_value_get_type(has_more_val) == JSONBoolean && json_value_get_boolean(has_more_val) == 1 && cursor_id_val);

    json_free_serialized_string(json_payload);
    json_value_free(root_value);
    curl_slist_free_all(headers);

    return result;
}


// void free_arango_db_result(ArangoDBResult *result)
// {
//     for (int i = 0; i < result->result_count; i++)
//     {
//         free(result->results[i]);
//     }
//     free(result->results);
//     free(result);
// }

// Function to execute ArangoDB query multiple times and benchmark
BenchmarkResult *execute_query_through_ArangoDB(const char *query, int iterations_count)
{
    // //write_log(logger, "---------start--------------------");

    CURL *curl;
    CURLcode res;
    Response response;
    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));

    if (benchmarks == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for benchmarks\n");

        return NULL;
    }
    curl = curl_easy_init();

    for (int i = 0; i < iterations_count; i++) {


        response.data = malloc(1); // Initialize empty response buffer
                                   // response.size = 0;
        response.size = 0;         // Reset response size for each iteration
        // printf("test");
        if (!curl)
        {
            fprintf(stderr, "Curl initialization failed\n");
            free(benchmarks);
            return NULL;
        }
        // time_t start_time = time(NULL);
        // time(&start_time);
        // //printf("start time_t value: %ld\n", (long)start_time);
        int number_of_docs = 0;

        // clock_t start_time;
        // clock_t start_query_time;
        // clock_t end_time;
        // // double execution_time;
        // start_time = clock();
        // end_time = clock();

        write_log(logger, "%s", query);


        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);


        // Build the graph from the SPARQL query
        Graph *graph = build_graph_from_sparql(query);

        // Default collection name (adjust if needed)
        // const char *collectionName = "WatdivDocument";

        if (graph) {
            //write_log(logger, "Execution simulation");

            // ##################################################################################
            // //  Generate the AQL query from the SPARQL graph
            char *AQLquery = generate_AQL_from_SPARQL(graph);

            //write_log(logger,"############ Query Execution %d ############", i);
            // start_query_time = clock();
            // clock_gettime(CLOCK_MONOTONIC_RAW, &start);


            // // Execute the query with a TTL of 60 seconds
            // ArangoDBResult *result = execute_AQL_query(AQLquery, 60);
            ArangoDBResult *result = execute_AQL_query(AQLquery, NULL, 60, curl, &res, &response);

            clock_gettime(CLOCK_MONOTONIC_RAW, &end);


            write_log(logger, "%s", AQLquery);

            // // Calculate result count
            number_of_docs = result ? result->result_count : 0;

            // // Clean up
            free(graph);
            free(AQLquery);
            free(result);
            // ##################################################################################
        } else {
           write_log(logger,"Failed to generate graph.");
        }
        // end_time = clock();

        // Calculate and log execution time
        // time_t end_time = time(NULL);


        // //printf("start time_t value: %ld\n", ctime(&start_time));

        // //printf("end time_t value: %ld\n", ctime(&end_time));

        // execution_time = difftime(end_time, start_time);
        // double exec_query_time = ((double)(end_time - start_query_time)) / CLOCKS_PER_SEC;
        // //write_log(logger, "ArangoDB query only time: %.6f seconds", exec_query_time);

        // double exec_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
        double exec_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
        //write_log(logger, "ArangoDB query num : %s", query_num_text);
        //write_log(logger, "ArangoDB Execution time: %.6f seconds", exec_time);
        //write_log(logger,"Number of results: %d", number_of_docs);

        // Save benchmark data
        benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
        benchmarks[i].execution_time = exec_time;
        benchmarks[i].number_of_results = number_of_docs;
        if (response.data)
            free(response.data);


        usleep(SLEEP_INTERVAL);  // Wait for 1 second
    }
    curl_easy_cleanup(curl);

    return benchmarks;
}

// Function to convert an array of BenchmarkResult to a JSON string
cJSON *benchmark_results_to_json(const BenchmarkResult *results, size_t count)
{
    // Create a JSON array
    cJSON *json_array = cJSON_CreateArray();

    for (size_t i = 0; i < count; i++)
    {
        // Create a JSON object for each BenchmarkResult
        cJSON *json_result = cJSON_CreateObject();

        cJSON_AddNumberToObject(json_result, "start_time", results[i].start_time);
        cJSON_AddNumberToObject(json_result, "execution_time", results[i].execution_time);
        cJSON_AddNumberToObject(json_result, "number_of_results", results[i].number_of_results);

        // Add this JSON object to the JSON array
        cJSON_AddItemToArray(json_array, json_result);
    }

    // Convert JSON array to string
    // char *json_string = cJSON_PrintUnformatted(json_array);

    // Clean up cJSON array object
    // cJSON_Delete(json_array);

    // return json_string; // Remember to free this string after use
    return json_array; // Remember to free this string after use
}

// void upsert_benchmark_result_in_arangodb(const char *collection_name, const char *query_origin, const char *query_num, const char *field_name, const char *result)
void upsert_benchmark_result_in_arangodb(const char *collection_name, const char *query_origin, const char *query_num, const char *class_str, const char *field_name, const char *sparql_query_content, cJSON *result)
{
    CURL *curl;
    CURLcode res;

    // JSON data for the upsert operation
    cJSON *aql_query = cJSON_CreateObject();
    char query_string[512];

    Response response;
    response.data = malloc(1); // Will be grown as needed by write_callback
    response.size = 0;

    // Construct the AQL query for upsert (insert if not exists, update if exists)
    snprintf(query_string, sizeof(query_string),
             "UPSERT { query_origin: @query_origin, query_class: @query_class, query_num: @query_num } "
             "INSERT { query_origin: @query_origin, query_class: @query_class, query_num: @query_num, %s: @result , SPARQL_query_content: @sparql_query_content} "
             "UPDATE { %s: @result} IN %s",
             field_name, field_name, collection_name);
    // //write_log(logger, "Update data: %s", query_string);
    // //write_log(logger, "Update data result: %s", result);

    // Add AQL query and bind variables to JSON payload
    cJSON_AddStringToObject(aql_query, "query", query_string);
    cJSON *bind_vars = cJSON_CreateObject();
    cJSON_AddStringToObject(bind_vars, "query_origin", query_origin);
    cJSON_AddStringToObject(bind_vars, "query_num", query_num);
    cJSON_AddStringToObject(bind_vars, "query_class", class_str);
    cJSON_AddStringToObject(bind_vars, "sparql_query_content", sparql_query_content);

    // cJSON_AddStringToObject(bind_vars, "result", result);
    cJSON_AddItemToObject(bind_vars, "result", result);
    cJSON_AddItemToObject(aql_query, "bindVars", bind_vars);

    // Convert JSON to string for POST
    char *aql_query_string = cJSON_PrintUnformatted(aql_query);

    // Initialize CURL for POST request to _api/cursor
    curl = curl_easy_init();
    if (curl)
    {
        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        // Set ArangoDB URL for AQL queries
        curl_easy_setopt(curl, CURLOPT_URL, ARANGO_URL);
        curl_easy_setopt(curl, CURLOPT_HTTPAUTH, (long)CURLAUTH_BASIC);
        curl_easy_setopt(curl, CURLOPT_USERNAME, USER);
        curl_easy_setopt(curl, CURLOPT_PASSWORD, PASS);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, aql_query_string);

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

        // Execute the request
        res = curl_easy_perform(curl);

        // //write_log(logger, "Response: %s", response);

        if (res != CURLE_OK)
        {
            fprintf(stderr, "CURL error: %s\n", curl_easy_strerror(res));
        }
        else
        {
            printf("Upsert operation successful for query number %s, field %s\n", query_num, field_name);
        }

        curl_slist_free_all(headers);
    }

    // Cleanup
    curl_easy_cleanup(curl);
    free(aql_query_string);
    cJSON_Delete(aql_query);
}

// Mock functions for database and benchmark operations
// void execute_query_through_Fuseki(const char *query, int iterations) { /* ... */ }
// void execute_query_through_Blazegraph(const char *query, int iterations) { /* ... */ }
// void execute_query_through_Tentris(const char *query, int iterations) { /* ... */ }



// size_t write_callback_tentris(void *data, size_t size, size_t nmemb, void *userp)
// {
//     size_t total_size = size * nmemb;
//     strcat((char *)userp, (char *)data);
//     return total_size;
// }

// #define MAX_BUFFER_SIZE 65536

// size_t write_callback_tentris(void *data, size_t size, size_t nmemb, void *userp)
// {
//     size_t total_size = size * nmemb;
//     char *buffer = (char *)userp;

//     // Ensure we don't overflow
//     if (buffer != NULL && strlen(buffer) + total_size < MAX_BUFFER_SIZE)
//     {
//         strncat(buffer, data, total_size);
//     }
//     else
//     {
//         fprintf(stderr, "Buffer overflow prevented in write callback.\n");
//         return 0; // Return 0 on error to terminate the transfer.
//     }

//     return total_size;
// }



// Initialize the buffer
void init_buffer(DynamicBuffer *buffer)
{
    buffer->data = (char *)malloc(INITIAL_BUFFER_SIZE);
    if (buffer->data == NULL)
    {
        fprintf(stderr, "Failed to allocate memory\n");
        exit(1);
    }
    buffer->size = 0;
    buffer->capacity = INITIAL_BUFFER_SIZE;
}

// Callback function to handle incoming data
size_t write_callback_tentris(void *data, size_t size, size_t nmemb, void *userp)
{
    size_t data_size = size * nmemb;
    DynamicBuffer *buffer = (DynamicBuffer *)userp;

    // Resize buffer if necessary
    if (buffer->size + data_size > buffer->capacity)
    {
        size_t new_capacity = buffer->capacity * 2;
        if (new_capacity < buffer->size + data_size)
        {
            new_capacity = buffer->size + data_size;
        }
        char *new_data = (char *)realloc(buffer->data, new_capacity);
        if (new_data == NULL)
        {
            fprintf(stderr, "Failed to allocate memory\n");
            return 0; // Returning 0 will cause libcurl to abort the request
        }
        buffer->data = new_data;
        buffer->capacity = new_capacity;
    }

    // Append the new data to buffer
    memcpy(buffer->data + buffer->size, data, data_size);
    buffer->size += data_size;
    buffer->data[buffer->size] = '\0'; // Null-terminate for string handling

    return data_size; // Return the number of bytes received
}

// Free buffer memory
void free_buffer(DynamicBuffer *buffer)
{
    free(buffer->data);
    buffer->data = NULL;
    buffer->size = 0;
    buffer->capacity = 0;
}

BenchmarkResult *execute_query_through_Tentris(const char *query, int iterations_count)
{
    const char *url = "http://127.0.0.1:9080/sparql";
    CURL *curl;
    CURLcode res;
    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));

    Response response;
    // response.data = malloc(1); // Will be grown as needed by write_callback
    // response.size = 0;

    if (benchmarks == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for benchmarks\n");
        return NULL;
    }

    // DynamicBuffer buffer;
    // init_buffer(&buffer);

    

    curl = curl_easy_init();
    if (!curl)
    {
        fprintf(stderr, "CURL initialization failed\n");
        free(benchmarks);
        return NULL;
    }

    for (int i = 0; i < iterations_count; i++)
    {
        // char response_data[4096] = {0}; // Store response data
        // double start_time = current_time();
        response.data = malloc(1);
        response.size = 0;
        // clock_t start_time;
        // start_time = clock();
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);

        // Set up CURL options
        curl_easy_setopt(curl, CURLOPT_URL, url);
        // curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback_tentris);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

        char *encoded_query = curl_easy_escape(curl, query, 0);
        // Set up query parameter
        char full_url[4096];
        snprintf(full_url, sizeof(full_url), "%s?query=%s", url, encoded_query);

       //write_log(logger, "Tentris query url: %s", full_url);

        curl_easy_setopt(curl, CURLOPT_URL, full_url);



        // Perform the GET request
        res = curl_easy_perform(curl);



        if (res == CURLE_OK)
        {
            //write_log(logger, "Tentris response data: %s", response.data);

            cJSON *json = cJSON_Parse(response.data);
            if (json)
            {
                cJSON *results = cJSON_GetObjectItem(json, "results");
                cJSON *bindings = cJSON_GetObjectItem(results, "bindings");
                int number_of_results = cJSON_GetArraySize(bindings);

                // char *json_string = cJSON_Print(results);
                // if (json_string != NULL)
                // {
                //     //printf("%s\n", json_string);
                //     cJSON_free(json_string); // Free the printed string
                // }
                // else
                // {
                //     //printf("Failed to print JSON content\n");
                // }

                // clock_t end_time;
                // end_time = clock();
                clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                // double exec_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
                double exec_time = (end.tv_sec - start.tv_sec) +
                                   (end.tv_nsec - start.tv_nsec) / 1e9;

                //write_log(logger,"Tentris query num : %s", query_num_text);
                //write_log(logger,"Tentris Execution time: %f", exec_time);

                //write_log(logger,"Number of results: %d", number_of_results);

                benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
                benchmarks[i].execution_time = exec_time;
                benchmarks[i].number_of_results = number_of_results;

                cJSON_Delete(json); // Free JSON memory
            }
            else
            {
                fprintf(stderr, "JSON parsing failed\n");
            }
        }
        else
        {
            fprintf(stderr, "Tentris: Request failed: %s\n", curl_easy_strerror(res));
        }

        free(response.data);

        // sleep(1); // Pause between iterations
        usleep(SLEEP_INTERVAL);
    }

    curl_easy_cleanup(curl);

    // Free dynamic buffer
    // free_buffer(&buffer);

    return benchmarks;
}

// void execute_query_through_rdf_3x(const char *query, int iterations) { /* ... */ }

// Function to execute a SPARQL query on Virtuoso and return benchmark results
BenchmarkResult *execute_query_through_virtuoso(const char *query, int iterations_count)
{
    CURL *curl;
    CURLcode res;
    Response response;
    // response.data = malloc(1); // Initialize empty response buffer
    // response.size = 0;

    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));

    if (benchmarks == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for benchmarks\n");

        return NULL;
    }

    //curl_global_init(CURL_GLOBAL_ALL);
    // //write_log(logger, "Connecting");

    for (int i = 0; i < iterations_count; i++)
    {
        curl = curl_easy_init();

        response.data = malloc(1); // Initialize empty response buffer
                                   // response.size = 0;
        response.size = 0; // Reset response size for each iteration

        if (!curl)
        {
            fprintf(stderr, "Curl initialization failed\n");
            free(benchmarks);
            return NULL;
        }
        char *encoded_query = curl_easy_escape(curl, query, 0);
        char *encoded_format = curl_easy_escape(curl, "application/sparql-results+json", 0);

        char postfields[2048];
        snprintf(postfields, sizeof(postfields),
                 "query=%s&default-graph-uri=%s&format=%s",
                 encoded_query, GRAPH_URI, encoded_format);

        // char url[1024];
        // snprintf(url, sizeof(url), "%s?default-graph-uri=%s&query=%s&format=application/sparql-results+json", SPARQL_ENDPOINT, GRAPH_URI, encoded_query);

        // clock_t start_time = clock();
        // clock_t end_time = clock();
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);

        // //write_log(logger, "url: %s", url);

        // curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_URL, SPARQL_ENDPOINT);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postfields);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);
        



        res = curl_easy_perform(curl);

        


        if (res != CURLE_OK)
        {
            fprintf(stderr, "virtuoso: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            // //write_log(logger, "response: %s", response);
            curl_easy_cleanup(curl);
            exit(EXIT_FAILURE);
            benchmarks[i].number_of_results = -1; // Indicate an error
        }
        else
        {
            //write_log(logger, "response: %s", response);

            cJSON *json_response = cJSON_Parse(response.data);
            if (json_response)
            {
                cJSON *results = cJSON_GetObjectItemCaseSensitive(json_response, "results");
                if (results)
                {
                    cJSON *bindings = cJSON_GetObjectItemCaseSensitive(results, "bindings");
                    int num_results = cJSON_GetArraySize(bindings);
                    benchmarks[i].number_of_results = num_results;
                }
                else
                {
                    benchmarks[i].number_of_results = 0;
                }
                // end_time = clock();
                clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                cJSON_Delete(json_response);
            }
            else
            {
                fprintf(stderr, "virtuoso: Failed to parse JSON response\n");
                benchmarks[i].number_of_results = -1;
            }
        }

        // double execution_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
        double exec_time = (end.tv_sec - start.tv_sec) +
                           (end.tv_nsec - start.tv_nsec) / 1e9;

        benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
        benchmarks[i].execution_time = exec_time;

        free(response.data);
        // response.data = malloc(1); // Reset the response buffer

        // sleep(1);
        usleep(SLEEP_INTERVAL);

        curl_easy_cleanup(curl);
    }

    //curl_global_cleanup();
    return benchmarks;
}

BenchmarkResult *execute_query_through_virtuoso_test(const char *query, int iterations_count)
{
    // const char *url = "http://127.0.0.1:9080/sparql";
    CURL *curl;
    CURLcode res;
    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));

    Response response;
    // response.data = malloc(1); // Will be grown as needed by write_callback
    // response.size = 0;

    if (benchmarks == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for benchmarks\n");
        curl_easy_cleanup(curl);
        exit(EXIT_FAILURE);
        return NULL;
    }

    // DynamicBuffer buffer;
    // init_buffer(&buffer);

    curl = curl_easy_init();
    if (!curl)
    {
        fprintf(stderr, "CURL initialization failed\n");
        free(benchmarks);
        return NULL;
    }

    for (int i = 0; i < iterations_count; i++)
    {
        // char response_data[4096] = {0}; // Store response data
        // double start_time = current_time();
        response.data = malloc(1);
        response.size = 0;
        // clock_t start_time;
        // start_time = clock();

        char *encoded_query = curl_easy_escape(curl, query, 0);
        char *encoded_format = curl_easy_escape(curl, "application/sparql-results+json", 0);

        char postfields[2048];
        snprintf(postfields, sizeof(postfields),
                 "query=%s&default-graph-uri=%s&format=%s",
                 encoded_query, GRAPH_URI, encoded_format);

        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);

        // Set up CURL options
        // curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_URL, SPARQL_ENDPOINT);

        // curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback_tentris);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postfields);

        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

        // char *encoded_query = curl_easy_escape(curl, query, 0);
        // // Set up query parameter
        // char full_url[4096];
        // snprintf(full_url, sizeof(full_url), "%s?query=%s", url, encoded_query);

        // //write_log(logger, "Tentris query url: %s", full_url);

        // curl_easy_setopt(curl, CURLOPT_URL, full_url);

        // Perform the GET request
        res = curl_easy_perform(curl);

        if (res == CURLE_OK)
        {
            //write_log(logger, "Tentris response data: %s", response.data);

            cJSON *json = cJSON_Parse(response.data);
            if (json)
            {
                cJSON *results = cJSON_GetObjectItem(json, "results");
                cJSON *bindings = cJSON_GetObjectItem(results, "bindings");
                int number_of_results = cJSON_GetArraySize(bindings);

                // char *json_string = cJSON_Print(results);
                // if (json_string != NULL)
                // {
                //     //printf("%s\n", json_string);
                //     cJSON_free(json_string); // Free the printed string
                // }
                // else
                // {
                //     //printf("Failed to print JSON content\n");
                // }

                // clock_t end_time;
                // end_time = clock();
                clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                // double exec_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
                double exec_time = (end.tv_sec - start.tv_sec) +
                                   (end.tv_nsec - start.tv_nsec) / 1e9;

                //write_log(logger,"Tentris query num : %s", query_num_text);
                //write_log(logger,"Tentris Execution time: %f", exec_time);

                //write_log(logger,"Number of results: %d", number_of_results);

                benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
                benchmarks[i].execution_time = exec_time;
                benchmarks[i].number_of_results = number_of_results;

                cJSON_Delete(json); // Free JSON memory
            }
            else
            {
                fprintf(stderr, "JSON parsing failed\n");
            }
        }
        else
        {
            curl_easy_cleanup(curl);
            exit(EXIT_FAILURE);
            fprintf(stderr, "Virtuosotest: Request failed: %s\n", curl_easy_strerror(res));
        }

        free(response.data);

        // sleep(1); // Pause between iterations
        usleep(SLEEP_INTERVAL);
    }

    curl_easy_cleanup(curl);

    // Free dynamic buffer
    // free_buffer(&buffer);

    return benchmarks;
}

// Function to execute query through Fuseki
BenchmarkResult *execute_query_through_Fuseki(const char *query, int iterations_count)
{
    CURL *curl;
    CURLcode res;
    // clock_t start_time;
    // clock_t end_time;
    
    Response response;
    BenchmarkResult *benchmarks = malloc(sizeof(BenchmarkResult) * iterations_count);

    // Initialize CURL
    //curl_global_init(CURL_GLOBAL_ALL);
    curl = curl_easy_init();

   //write_log(logger,  "test");

    if (!curl)
    {
        fprintf(stderr, "Failed to initialize CURL.\n");
        free(benchmarks);
        return NULL;
    }
    char *encoded_query = curl_easy_escape(curl, query, 0);

    // Loop for the number of iterations
    for (int i = 0; i < iterations_count; i++)
    {
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        // start_time = clock();
        // end_time = clock();
        // Set CURL options
        curl_easy_setopt(curl, CURLOPT_URL, FUSEKI_ENDPOINT);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, query);
        // curl_easy_setopt(curl, CURLOPT_POSTFIELDS, encoded_query);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/sparql-query");
        headers = curl_slist_append(headers, "Accept: application/sparql-results+json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        // Prepare response structure for new data
        response.data = malloc(1);
        response.size = 0;

        // Measure start time
        // gettimeofday(&start, NULL);

        // Execute the query
       //write_log(logger,  "test");

        res = curl_easy_perform(curl);

        if (res != CURLE_OK)
        {
            fprintf(stderr, "fuseki: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        }
        else
        {
           //write_log(logger,  "test");

           //write_log(logger,  "response: %s", response);

            cJSON *json_response = cJSON_Parse(response.data);
            if (json_response)
            {
                cJSON *results = cJSON_GetObjectItemCaseSensitive(json_response, "results");
                if (results)
                {
                    cJSON *bindings = cJSON_GetObjectItemCaseSensitive(results, "bindings");
                    int num_results = cJSON_GetArraySize(bindings);
                    benchmarks[i].number_of_results = num_results;
                }
                else
                {
                    benchmarks[i].number_of_results = 0;
                }
                // end_time = clock();
                clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                cJSON_Delete(json_response);
            }
            else
            {
                fprintf(stderr, "fuseki: Failed to parse JSON response\n");
                benchmarks[i].number_of_results = -1;
            }
           
        }
       //write_log(logger,  "test");

        // double execution_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
        double exec_time = (end.tv_sec - start.tv_sec) +
                           (end.tv_nsec - start.tv_nsec) / 1e9;

        benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
        benchmarks[i].execution_time = exec_time;

        free(response.data);
        response.data = malloc(1); // Reset the response buffer

        // sleep(1);
        usleep(SLEEP_INTERVAL);
    }
    curl_easy_cleanup(curl);
    //curl_global_cleanup();
    return benchmarks;
}

BenchmarkResult *execute_query_through_Blazegraph(const char *query, int iterations_count)
{
    CURL *curl;
    CURLcode res;
    Response response;
    struct curl_slist *headers = NULL;
    //printf("blazegraph test\n");

    // //write_log(logger, "blazegraph test");

    // Allocate array for benchmark results
    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));
    if (benchmarks == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }

    response.data = malloc(1); // Initialize memory for the response
    response.size = 0;
    //printf("blazegraph test\n");

    curl = curl_easy_init();
    if (!curl)
    {
        fprintf(stderr, "Failed to initialize CURL\n");
        free(benchmarks);
        return NULL;
    }

    headers = curl_slist_append(headers, "Accept: application/json");

    char url[4096];
    char *encoded_query = curl_easy_escape(curl, query, 0);

    snprintf(url, sizeof(url), "%s?query=%s&format=json", BLAZEGRAPH_URL, encoded_query);
    // snprintf(url, sizeof(url), "%s?query=%s&format=json", BLAZEGRAPH_URL, query);
    // char *encoded_url = curl_easy_escape(curl, url, 0);
    //printf("blazegraph url: %s\n", url);

    for (int i = 0; i < iterations_count; i++)
    {
        response.size = 0;

        curl_easy_setopt(curl, CURLOPT_URL, url);
        // curl_easy_setopt(curl, CURLOPT_URL, encoded_url);
        // //printf("blazegraph url: %s", url);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60L);

        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        res = curl_easy_perform(curl);


        if (res != CURLE_OK)
        {
            fprintf(stderr, "blazegraph: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            benchmarks[i] = (BenchmarkResult){0, 0, 0}; // Error case
        }
        else
        {

            // Parse the JSON response
            cJSON *json = cJSON_Parse(response.data);
            if (json == NULL)
            {
                fprintf(stderr, "blazegraph: Failed to parse JSON\n");
                benchmarks[i].number_of_results = 0;
            }
            else
            {
                cJSON *results = cJSON_GetObjectItem(json, "results");
                cJSON *bindings = cJSON_GetObjectItem(results, "bindings");
                benchmarks[i].number_of_results = cJSON_GetArraySize(bindings);

                clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                cJSON_Delete(json);
            }
            double execution_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

            double start_time = start.tv_sec + start.tv_nsec / 1e9;
            benchmarks[i].start_time = start_time;
            benchmarks[i].execution_time = execution_time;

            // //printf("Iteration %d: Start Time = %.6f, Execution Time = %.6f, Number of Results = %d\n", i + 1, benchmarks[i].start_time, benchmarks[i].execution_time, benchmarks[i].number_of_results);
        }

        usleep(SLEEP_INTERVAL);
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    free(response.data);

    return benchmarks;
}

BenchmarkResult *execute_query_through_rdf_3x(const char *query, int iterations_count)
{
    // Command with placeholder for the query
    char command[512];
    snprintf(command, sizeof(command), "docker exec rdf3x-container bash -c \"/gh-rdf3x/bin/rdf3xquery /gh-rdf3x/bin/watdivprefixed <(echo -e \\\"%s\\\") 2>/dev/null\"", query);

    // printf("command rdf-3x %s", command);

        // Allocate memory for BenchmarkResult array
    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));
    if (!benchmarks)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }

    for (int i = 0; i < iterations_count; i++)
    {
        // Measure start time
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        // Open the command for reading
        FILE *fp = popen(command, "r");
        if (fp == NULL)
        {
            perror("Failed to run command");
            free(benchmarks);
            return NULL;
        }

        // Capture and count the results
        int results_count = 0;
        char line[256];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            results_count++;
        }

        // Close the command
        pclose(fp);

        // Measure end time and calculate execution time
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        double execution_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        // Print and store results
        // printf("rdf-3x Execution time: %f seconds\n", execution_time);
        // printf("Number of results: %d\n", results_count);

        // Store the results in benchmarks array
        benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
        benchmarks[i].execution_time = execution_time;
        benchmarks[i].number_of_results = results_count;

        // Sleep for 1 second between iterations
        sleep(1);
    }

    return benchmarks;
}

// Function to execute SPARQL query on GraphDB
// Function to execute SPARQL query on GraphDB
BenchmarkResult *execute_query_through_GraphDB(const char *query, int iterations_count)
{
    const char *graphdb_endpoint = "http://localhost:7200/repositories/watdivprefixed"; // Replace with your endpoint URL
    Response response;

    BenchmarkResult *benchmarks = malloc(iterations_count * sizeof(BenchmarkResult));

    response.data = malloc(1); // Initialize memory for the response
    response.size = 0;

    if (benchmarks == NULL)
    {
        perror("Failed to allocate memory for BenchmarkResult");
        return NULL;
    }

    CURL *curl;
    CURLcode res;
    // Set HTTP headers
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/sparql-query");
    headers = curl_slist_append(headers, "Accept: application/sparql-results+json");

    //curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl)
    {
        for (int i = 0; i < iterations_count; i++)
        {
            response.size = 0;

            // Set up curl options
            curl_easy_setopt(curl, CURLOPT_URL, graphdb_endpoint);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, query);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(query));
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60L);


            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

            // Measure start time
            struct timespec start, end;
            clock_gettime(CLOCK_MONOTONIC_RAW, &start);

            // Execute the query
            res = curl_easy_perform(curl);



            if (res != CURLE_OK)
            {
                fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
                benchmarks[i].number_of_results = -1; // Error indicator
            }
            else
            {

                // Parse the JSON response
                cJSON *json = cJSON_Parse(response.data);
                if (json == NULL)
                {
                    fprintf(stderr, "GraphdB: Failed to parse JSON\n");
                    benchmarks[i].number_of_results = 0;
                }
                else
                {
                    cJSON *results = cJSON_GetObjectItem(json, "results");
                    cJSON *bindings = cJSON_GetObjectItem(results, "bindings");
                    benchmarks[i].number_of_results = cJSON_GetArraySize(bindings);

                    clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                    cJSON_Delete(json);
                }
                // clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                // // Parse JSON response to get the number of results
                // struct json_object *parsed_json;
                // struct json_object *results;
                // struct json_object *bindings;

                // parsed_json = json_tokener_parse(response.data);
                // if (json_object_object_get_ex(parsed_json, "results", &results) &&
                //     json_object_object_get_ex(results, "bindings", &bindings))
                // {
                //     benchmarks[i].number_of_results = json_object_array_length(bindings);
                // }
                // else
                // {
                //     benchmarks[i].number_of_results = 0;
                // }
                // json_object_put(parsed_json); // Free JSON object
            }

            // Measure end time
            
            double execution_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
            benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;
            benchmarks[i].execution_time = execution_time;

            // Clean up headers and free response data for next iteration
            // free(response.data);

            // printf("Iteration %d - Execution time: %f seconds, Results: %d\n", i + 1, execution_time, benchmarks[i].number_of_results);
             usleep(SLEEP_INTERVAL);
        }

        // curl_easy_cleanup(curl);
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    free(response.data);

    return benchmarks;
}

// Function to execute the query through RDF4J and return benchmarking results
BenchmarkResult *execute_query_through_rdf4j(const char *query, int iterations_count)
{
    CURL *curl;
    CURLcode res;
    struct curl_slist *headers = NULL;
    char url[1024];
    // char data[16384]; // Buffer to store the response
    BenchmarkResult *benchmarks = malloc(sizeof(BenchmarkResult) * iterations_count);

    Response response;
    response.data = malloc(1); // Initialize memory for the response
    response.size = 0;

    // Set the RDF4J SPARQL endpoint URL
    snprintf(url, sizeof(url), "%s", RDF4J_URL); // Assuming the repository URL is in the form http://localhost:8080/rdf4j-server/repositories/{repository_id}

    // Set up libcurl
    //curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    if (curl)
    {
        // Set the HTTP headers
        // headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
        headers = curl_slist_append(headers, "Content-Type: application/sparql-query");

        headers = curl_slist_append(headers, "Accept: application/sparql-results+json");

        // Loop for multiple iterations
        for (int i = 0; i < iterations_count; i++)
        {
            response.size = 0;

            // Clear the response buffer
            // memset(data, 0, sizeof(data));

            // Prepare the POST data for the SPARQL query
            char *encoded_query = curl_easy_escape(curl, query, 0);

            char post_data[2048];
            snprintf(post_data, sizeof(post_data), "%s", query);
            // snprintf(post_data, sizeof(post_data), "%s", encoded_query);

            // Get the start time
            struct timespec start, end;
            clock_gettime(CLOCK_MONOTONIC_RAW, &start);
            clock_gettime(CLOCK_MONOTONIC_RAW, &end);

            // Set curl options
            curl_easy_setopt(curl, CURLOPT_URL, url);
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

            // Execute the request
            res = curl_easy_perform(curl);

          
            // Check the result
            // BenchmarkResult result;
            benchmarks[i].start_time = start.tv_sec + start.tv_nsec / 1e9;

            if (res == CURLE_OK)
            {

                // //write_log(logger, "rdf4j response %s:", response);

                cJSON *json = cJSON_Parse(response.data);
                if (json == NULL)
                {
                    fprintf(stderr, "RDF4J: Failed to parse JSON\n");
                    benchmarks[i].number_of_results = 0;
                }
                else
                {
                    cJSON *results = cJSON_GetObjectItem(json, "results");
                    cJSON *bindings = cJSON_GetObjectItem(results, "bindings");
                    // //write_log(logger, "rdf4j response %s:", bindings);

                    benchmarks[i].number_of_results = cJSON_GetArraySize(bindings);
                    // //write_log(logger, "rdf4j response %d:", benchmarks[i].number_of_results);

                    clock_gettime(CLOCK_MONOTONIC_RAW, &end);

                    cJSON_Delete(json);
                }
                // // Parse the response JSON to count the number of results
                // struct json_object *parsed_json = json_tokener_parse(data);
                // struct json_object *results_obj = NULL;

                // if (json_object_object_get_ex(parsed_json, "results", &results_obj))
                // {
                //     struct json_object *bindings_obj = NULL;
                //     if (json_object_object_get_ex(results_obj, "bindings", &bindings_obj))
                //     {
                //         result.number_of_results = json_object_array_length(bindings_obj);
                //     }
                //     else
                //     {
                //         result.number_of_results = 0;
                //     }
                // }
                // else
                // {
                //     result.number_of_results = 0;
                // }
                // Get the end time
                clock_gettime(CLOCK_MONOTONIC_RAW, &end);
                double execution_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
                benchmarks[i].execution_time = execution_time;

                // Save the benchmark result
                // benchmarks[i] = result;
            }
            else
            {
                fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            }
            usleep(SLEEP_INTERVAL);
            // Print execution time and number of results
            // printf("RDF4J execution time for iteration %d: %f seconds\n", i + 1, result.execution_time);
            // printf("Number of results: %d\n", result.number_of_results);
        }

        // Clean up the curl session
        curl_easy_cleanup(curl);
    }

    // Clean up the headers list
    curl_slist_free_all(headers);

    // Clean up global curl state
    //curl_global_cleanup();

    return benchmarks;
}



typedef enum { PICK_RANDOM, PICK_FIRST } PickMode;

// int exclude_classes[] = {9, 15, 36, 39, 44, 61, 68, 80, 81, 85, 86, 92, 102, 103, 110}; // Example class IDs to skip
// int exclude_count = sizeof(exclude_classes)/sizeof(exclude_classes[0]);

// int should_skip_class(int class_id) {
//     for (int i = 0; i < exclude_count; i++) {
//         if (exclude_classes[i] == class_id)
//             return 1;
//     }
//     return 0;
// }

// Dictionary of queries, indexed by query_num
// (implemented as Query** in read_queries_from_file)
typedef Query* QueryDict;

// Represents a query class (C, F, L, S, …)
typedef struct {
    char class_type[8];     // e.g. "C", "F", "L", "S"
    char class_id[MAX_KEY_LENGTH];           // e.g. 1, 2, 3…
    Query **queries;           // list of query IDs belonging to this class
    int query_count;        // number of queries
    char *pattern_sparql;   // representative SPARQL pattern for this class
} QueryClass;


typedef struct {
    const char *name;
    const char *save_as;
    int iterations;
    int enabled;
} DatabaseConfig;





Query **read_queries_from_file(const char *input_file, int *count) {
    FILE *file = fopen(input_file, "r");
    // //write_log(logger, "Reading queries from file: %s\n", input_file);

    if (!file) {
        fprintf(stderr, "Error opening file: %s\n", input_file);
        exit(EXIT_FAILURE);
    }
    // //write_log(logger, "Reading queries from file: %s\n", input_file);

    // allocate array of pointers, initialized to NULL
    Query **queries_dict = calloc(MAX_QUERY_NUM + 1, sizeof(Query*));

    char line[MAX_LINE_LENGTH];
    char query_buffer[MAX_LINE_LENGTH * 10];
    char query_num_str[20];
    int current_query_num = -1;
    bool in_query = false;
    *count = 0;

    while (fgets(line, sizeof(line), file)) {
        //   //write_log(logger, "Line: %s", line);

        if (strncmp(line, "# Query", 7) == 0) {
            if (in_query) {
                // save previous query
                Query *q = malloc(sizeof(Query));
                q->query_num = current_query_num;
                q->query = strdup(query_buffer);
                queries_dict[*count] = q;
                (*count)++;
                // //write_log(logger, "In query");
                // //write_log(logger, "Query num: %d", q->query_num);
                // //write_log(logger, "Query: %s", q->query);

                 // start new query
                sscanf(line, "# Query %s", query_num_str);
                current_query_num = atoi(query_num_str);
                query_buffer[0] = '\0';
               
            }
            // //write_log(logger, "Not In query");

            // start new query
            sscanf(line, "# Query %s", query_num_str);
            current_query_num = atoi(query_num_str);
            

            query_buffer[0] = '\0';
            in_query = true;
            sscanf(line, "# In query = true %s", query_num_str);

        } else if (in_query) {
            strcat(query_buffer, line);
        }
    }

    // save the last query
    if (in_query) {
        // //write_log(logger, "In query end");
        //  //write_log(logger, "Query num end: %d", current_query_num);
        //  //write_log(logger, "Query end: %s", query_buffer);

        Query *q = malloc(sizeof(Query));
        q->query_num = current_query_num;
        // //write_log(logger, "Query num %d", q->query_num);

        q->query = strdup(query_buffer);
        query_buffer[0] = '\0';

        // //write_log(logger, "Query: %s", q->query);

        queries_dict[*count] = q;
        (*count)++;
    }

    // //write_log(logger, "Count queries= %d\n", *count);


    fclose(file);
    return queries_dict;  // dictionary-like, index = query_num
}


// int extract_class_id_from_filename(const char *filename) {
//     // e.g., C1.txt.sparql → 1
//     int id = -1;
//     if (filename[0] == 'C') {
//         id = atoi(&filename[1]);
//     }
//     return id;
// }

void extract_class_id_from_filename(const char *filename, char *class_id_str, size_t buf_size) {
    // get basename (strip path if present)
    // //write_log(logger, "Extract class id from filename: %s\n", filename);

    const char *basename = strrchr(filename, '/'); 
    basename = (basename) ? basename + 1 : filename;

    // //write_log(logger, "Basename: %s\n", basename);

    // copy until '.' (strip extension)
    strncpy(class_id_str, basename, buf_size - 1);
    class_id_str[buf_size - 1] = '\0';
    char *dot = strchr(class_id_str, '.');
    if (dot) *dot = '\0';
    
    // //write_log(logger, "Obtained class id: %s\n", class_id_str);
    
}


QueryClass* load_classes_from_folder(const char *folder_path, int *total_classes) {
    DIR *dir;
    struct dirent *entry;

    dir = opendir(folder_path);
    if (!dir) {
        fprintf(stderr, "Error opening folder: %s\n", folder_path);
        return NULL;
    }

    // First, count the number of class files
    int count = 0;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".sparql")) count++;
    }

    if (count == 0) {
        closedir(dir);
        *total_classes = 0;
        return NULL;
    }

    // Allocate array of QueryClass
    QueryClass *classes = malloc(count * sizeof(QueryClass));
    // memset(classes, 0, count * sizeof(QueryClass));

    // Rewind directory to iterate again
    rewinddir(dir);

    int idx = 0;
    while ((entry = readdir(dir)) != NULL) {
        // //write_log(logger, "Class File %s\n", entry->d_name);

        if (!strstr(entry->d_name, ".sparql")) continue;

        // //write_log(logger, "###Class File %s\n", entry->d_name);


        extract_class_id_from_filename(entry->d_name, classes[idx].class_id, MAX_KEY_LENGTH);
        // if (class_id < 0) continue;

        // Build full path
        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s/%s", folder_path, entry->d_name);

        // //write_log(logger, "Reading File %s\n",filepath);


        // Read queries from class file
        Query **queries_dict = read_queries_from_file(filepath, &classes[idx].query_count);

        // //write_log(logger, "End Reading File %s\n",filepath);
        // //write_log(logger, "Test info of first query: Query num: %d, Query: %s\n",queries_dict[0]->query_num,queries_dict[0]->query);

        // classes[idx].class_id = class_id;
        // classes[idx].query_nums = query_nums;
        classes[idx].queries = queries_dict;

        //write_log(logger, "Test bis info of class %d, class id: %s, first query: Query num: %d", idx, classes[idx].class_id, classes[idx].queries[0]->query_num);

        // classes[idx].query_count = length(queries_dict);
        classes[idx].pattern_sparql = NULL; // optional, could parse first query pattern

        idx++;

        // Cleanup queries_dict itself; the Query* structs can be freed later after benchmark
        // free(queries_dict);
    }

    // //write_log(logger, "Test bis bis info of first class first query: Query num: %d",classes[0].queries[0]->query_num);


    closedir(dir);
    *total_classes = idx;
    return classes;
}



void launch_benchmarks_from_classes(
        QueryClass *classes, 
        int total_classes,
        DatabaseConfig *configs, 
        int db_count,
        int queries_per_class, 
        PickMode mode,
        const char *queries_origin)
{
    for (int c = 0; c < total_classes; c++) {

        QueryClass *cls = &classes[c];
        int class_id = cls->class_id;

        if(strcmp(cls->class_id,"L1")!=0) {
            //write_log(logger, "Skipping non F5 class");
            continue;
        }

        // if (should_skip_class(class_id)) {
        //     //write_log(logger, "Skipping class %d\n", class_id);
        //     continue;
        // }

        write_log(logger, "\n===== Class %s =====", cls->class_id);
        // if (cls->pattern_sparql)
        //     write_log(logger, "Pattern:\n%s", cls->pattern_sparql);

        // int pick_count = (queries_per_class > 0 && queries_per_class < cls->query_count) 
        //                     ? queries_per_class 
        //                     : cls->query_count;

        // int *picked_queries = malloc(sizeof(int) * pick_count);
        // pick_queries(cls->queries, cls->query_count, picked_queries, pick_count, mode);

        //write_log(logger, "Query count: %d", cls->query_count);

        // //write_log(logger, "Query count: %d", classes[c].queries[1]->query_num);


        // //write_log(logger, "Firts query text %s", cls->queries[1]->query);


        for (int j = 0; j < cls->query_count; j++) {
            // int query_num = picked_queries[j];
            if(cls->queries==NULL) {
                //write_log(logger, "Query %d in class %s is NULL", j, cls->class_id);
                // continue;
            }
            // //write_log(logger, "Manage query text %s", cls->queries[j]->query);
            // //write_log(logger, "Manage query %d", cls->queries[j]->query_num);

            int query_num = cls->queries[j]->query_num;

            char query_num_class_text[MAX_QUERY_NUM_TEXT_LENGTH], class_text[MAX_QUERY_NUM_TEXT_LENGTH], query_text[MAX_QUERY_NUM_TEXT_LENGTH];
            snprintf(class_text, sizeof(class_text), "%s",cls->class_id);
            snprintf(query_text, sizeof(query_text), "%d", query_num);
            snprintf(query_num_class_text, sizeof(query_num_class_text), "%sQ%d", class_text, query_num);

            // Check query exists
            if (cls->queries[j] == NULL) {
                //write_log(logger, "Query %s not defined", query_num_class_text);
                continue;
            }

                //write_log(logger, "Query %s", query_num_class_text);


            // Run against enabled databases
            for (int i = 0; i < db_count; i++) {
                if (!configs[i].enabled) continue;

                BenchmarkResult *results = NULL;

                write_log(logger, "\nClass: %s", class_text);
                write_log(logger, "Query: %d", query_num);

                // Select DB execution
                 if (strcmp(configs[i].name, "ArangoDB") == 0) {
                    results = execute_query_through_ArangoDB(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "Fuseki") == 0) {
                    results = execute_query_through_Fuseki(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "Blazegraph") == 0) {
                    results = execute_query_through_Blazegraph(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "Tentris") == 0) {
                    results = execute_query_through_Tentris(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "Virtuoso") == 0) {
                    results = execute_query_through_virtuoso(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "GraphDB") == 0) {
                    results = execute_query_through_GraphDB(cls->queries[j]->query, configs[i].iterations);
                } else if (strcmp(configs[i].name, "RDF4J") == 0) {
                    results = execute_query_through_rdf4j(cls->queries[j]->query, configs[i].iterations);
                }

                if (results) {
                    float mean_time = 0;
                    for (int k = 1; k < configs[i].iterations; k++) { // exclude first iteration
                        mean_time += results[k].execution_time;
                    }
                    mean_time /= (configs[i].iterations - 1);

                    upsert_benchmark_result_in_arangodb(
                        "benchmarkResultsByClasses",
                        queries_origin,
                        query_text,
                        class_text,
                        configs[i].save_as,
                        cls->queries[j]->query,
                        benchmark_results_to_json(results, configs[i].iterations)
                    );

                    write_log(logger, "%s Execution time: %.8f, num results: %d",
                              configs[i].name, mean_time, results->number_of_results);
                }

                usleep(SLEEP_INTERVAL);
            }
        }

        // free(picked_queries);
    }
}



int main() {

    PickMode mode = PICK_FIRST; // or PICK_RANDOM

    // Database configurations
    DatabaseConfig configs[] = {
        // Add more DB configs here if needed
        // {"ArangoDB",   "ArangoDB_Redis_min_cost_path_global_C_version_time_new_gen_pred_pair_batch100K_v5", ITERATIONS, 1},
        //    {"ArangoDB",   "ArangoDB_Redis_min_cost_path_global_with_classic_classes_C_version_time_new_gen_pred_pair_batch100", ITERATIONS, 1},
           {"ArangoDB",   "ArangoDB_Redis_min_cost_path_global_with_classic_classes_C_version_time_new_gen_pred_pair_batch100_test_1", ITERATIONS, 1},
        // {"Fuseki",     "Fuseki_with_classic_classes_C_version_time", ITERATIONS, 1},
        // {"Blazegraph",   "Blazegraph_with_classic_classes_C_version_time", ITERATIONS, 1},
        // {"Tentris",    "Tentris_C_version_time", ITERATIONS, 1},
        // {"Virtuoso",   "Virtuoso_with_classic_classes_C_version_time", ITERATIONS, 1},
        // {"GraphDB",    "GraphDB_with_classic_classes_C_version_time", ITERATIONS, 1},
        // {"RDF4J",      "RDF4J_C_version_time", ITERATIONS, 1}
    };

    logger = malloc(sizeof(Logger));
    char *log_filename = "ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final.log";
   
    // const char *json_file = "watdiv/similarity_classes_keep_var_names.json";
    const char *queries_origin = "watdiv10M_without_cycles";

    const char *classes_folder = "ArangoDB/query/queries_set/watdiv_queries_by_type";   // NEW: folder with class files

    int total_classes = 0;

    int db_count = sizeof(configs) / sizeof(configs[0]);

    // Options
    int run_all_queries_per_class = 0;  // 0 = select only first N queries per class
    int queries_per_class = 10;         // Number of queries per class if not running all
    
    


    init_logger(log_filename);

    subject_lookup = build_lookup(precedence_subject, precedence_subject_size);
    object_lookup  = build_lookup(precedence_object, precedence_object_size);


    // Initialize libcurl globally
    res = curl_global_init(CURL_GLOBAL_ALL);
    if (res != CURLE_OK)
    {
        fprintf(stderr, "//curl_global_init() failed: %s\n", curl_easy_strerror(res));
        return 1;
    }



    // Load classes from folder
    QueryClass *classes = load_classes_from_folder(classes_folder, &total_classes);
    if (!classes) {
        fprintf(stderr, "Failed to load classes from folder.\n");
        return 1;
    }

    write_log(logger, "Loaded %d classes from folder '%s'.\n", total_classes, classes_folder);


    //write_log(logger, "First class %s, First query num:  %d", classes[0].class_id, classes[0].queries[0]->query_num);
    

    // Launch benchmarks
    launch_benchmarks_from_classes(
        classes,
        total_classes,
        configs,
        db_count,
        queries_per_class,
        // run_all_queries_per_class,
        mode,
        queries_origin
    );

    // Cleanup
    for (int i = 0; i < total_classes; i++) {
        free(classes[i].queries);
        free(classes[i].pattern_sparql);
    }
    free(classes);
    // close_logger(logger);

    // Run ALL queries per class
    // launch_benchmarks_from_classes(json_file, queries_origin, 1, 0, excluded, 2, PICK_FIRST);


    // launch_benchmarks();

    // Clean up libcurl globally
    curl_global_cleanup(); 

    return 0;
}


