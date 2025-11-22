#!/bin/bash

OUTPUT_FILE="watdiv/watdiv.10M/code/log/scripts_execution_times.txt"

# Clear previous output
> "$OUTPUT_FILE"

measure_time () {
    CMD="$1"
    START=$(date +%s.%N)

    eval "$CMD"

    END=$(date +%s.%N)
    DURATION=$(echo "$END - $START" | bc)

    # Convert seconds → h, m, s, ms
    ms=$(echo "$DURATION * 1000" | bc | cut -d. -f1)
    hours=$(( ms / 3600000 ))
    minutes=$(( (ms % 3600000) / 60000 ))
    seconds=$(( (ms % 60000) / 1000 ))
    millis=$(( ms % 1000 ))

    HMSMS=$(printf "%02dh %02dm %02ds %03dms" "$hours" "$minutes" "$seconds" "$millis")

    echo "$CMD : $HMSMS (${DURATION}s)" >> "$OUTPUT_FILE"
}

measure_time 'python3 "watdiv/watdiv.10M/code/Phase1_compress_rdf/step1_watdiv_reformat_tripples_with_standard_namespaces.py"'
measure_time 'python3 "watdiv/watdiv.10M/code/Phase2_aggregate_and_load_rdf_into_rdf_doc/step2_arangodb_watdiv_generate_document_from_tripples_with_standard_namespace_otherformat.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase2_aggregate_and_load_rdf_into_rdf_doc/step3_arangodb_watdiv_generate_object_document_from_tripples_with_standard_namespace_otherformat.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase2_aggregate_and_load_rdf_into_rdf_doc/step3_arangodb_watdiv_insert_object_documents_otherformat_with_standard_namespace_indexed.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase2_aggregate_and_load_rdf_into_rdf_doc/step4_arangodb_watdiv_insert_documents_otherformat_with_standard_namespace_indexed.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase3_index_rdf_doc/step5_arangodb_index_all_predicate_attributes.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase3_index_rdf_doc/step6_arangodb_object_index_all_predicate_attributes.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase4_generate_and_index_predicates_subsets/step7_arangodb_oneCollectPerPredicate_create_setFilters_collection_and_setFilter_attribut.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase4_generate_and_index_predicates_subsets/step8_arangodb_oneCollectPerPredicate_create_objects_setFilters_collection_and_objects_setFilter_attribut.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase4_generate_and_index_predicates_subsets/step9_arangodb_add_subject_object_setfilter_indexes.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase5_edges_collections_creation/step10_arangodb_oneCollectPerPredicate_create_edge_collect_and_insert_edge.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase5_edges_collections_creation/step11_arangodb_oneCollectPerPredicate_create_objects_edge_collect_and_insert_edge.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase6_calculate_statistics/step12_arangodb_oneCollectPerPredicate_calculate_and_save_number_occurence_per_attributs_set.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase6_calculate_statistics/step13_arangodb_oneCollectPerPredicate_object_calculate_and_save_number_occurence_per_attributs_set.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase6_calculate_statistics/step14_arangodb_oneCollectPerPredicate_calculate_subject_and_object_attributs_elements_count_per_attribut.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase6_calculate_statistics/step15_arangodb_oneCollectPerPredicate_calculate_join_number_per_child_and_or_parent_per_setFilter.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase6_calculate_statistics/step16_arangodb_oneCollectPerPredicate_calculate_object_join_number_per_parent_per_setFilter.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase7_predicates_pair_edges_collection_creation/step17_arangodb_create_edge_collect_of_predicate_pairs_and_insert_edges.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase7_predicates_pair_edges_collection_creation/step18_arangodb_create_edge_collect_of_predicate_pairs_and_insert_inbound_edges_multi_core.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase7_predicates_pair_edges_collection_creation/step19_arangodb_create_edge_collect_of_predicate_pairs_to_object_and_insert_edges_multi_core.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase7_predicates_pair_edges_collection_creation/step20_arangodb_create_edge_collect_of_predicate_pairs_to_object_and_insert_inbound_edges_multi_core.py"'
# measure_time 'python3 "watdiv/watdiv.10M/code/Phase8_import_statistics_to_redis/step21_redis_import_from_arango.py"'
