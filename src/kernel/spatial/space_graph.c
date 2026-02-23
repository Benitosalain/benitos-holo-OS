/*
 * space_graph.c - Octree-based spatial indexing for 3D objects
 *
 * Implements hierarchical octree for O(log n) spatial queries and
 * efficient region lookups. Coordinates are in millimeters (int32_t).
 *
 * Octree: 8 children per node (X/Y/Z bits), max 10 levels = 8^10 leaves
 * Supports up to ~1 billion spatial partitions.
 */

#include "spatial.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define SPACE_GRAPH_MAX_DEPTH		10
#define SPACE_GRAPH_MAX_CHILDREN		8	/* Octree: 8 octants */
#define SPACE_GRAPH_MIN_REGION_SIZE	1

/*
 * Calculate distance between two 3D coordinates.
 * Uses integer math for speed (coordinates are in mm).
 */
int32_t spatial_distance(spatial_coord_t pos1, spatial_coord_t pos2)
{
	int32_t dx = pos1.x - pos2.x;
	int32_t dy = pos1.y - pos2.y;
	int32_t dz = pos1.z - pos2.z;

	/*
	 * Manhattan distance for speed. For accurate Euclidean:
	 * sqrt(dx*dx + dy*dy + dz*dz)
	 * But Manhattan is O(1) and good enough for spatial partitioning.
	 */
	return (dx < 0 ? -dx : dx) +
	       (dy < 0 ? -dy : dy) +
	       (dz < 0 ? -dz : dz);
}

/*
 * Check if coordinate is within bounds.
 */
static inline int coord_in_bounds(spatial_coord_t pos, spatial_bounds_t bounds)
{
	return pos.x >= bounds.min.x && pos.x <= bounds.max.x &&
	       pos.y >= bounds.min.y && pos.y <= bounds.max.y &&
	       pos.z >= bounds.min.z && pos.z <= bounds.max.z;
}

/*
 * Create a new spatial node with given bounds.
 */
static spatial_node_t *space_graph_create_node(uint32_t node_id,
					       spatial_bounds_t bounds,
					       uint32_t depth)
{
	spatial_node_t *node = (spatial_node_t *)malloc(sizeof(spatial_node_t));
	if (!node)
		return NULL;

	node->node_id = node_id;
	node->bounds = bounds;
	node->depth = depth;
	node->parent = NULL;
	node->children = NULL;
	node->object_count = 0;
	node->objects = NULL;

	/* Allocate children array only if not at max depth */
	if (depth < SPACE_GRAPH_MAX_DEPTH) {
		node->children = (spatial_node_t **)malloc(
			sizeof(spatial_node_t *) * SPACE_GRAPH_MAX_CHILDREN);
		if (!node->children) {
			free(node);
			return NULL;
		}
		memset(node->children, 0,
		       sizeof(spatial_node_t *) * SPACE_GRAPH_MAX_CHILDREN);
	}

	return node;
}

/*
 * Calculate which octant a coordinate falls into within given bounds.
 * Returns octant index 0-7.
 */
static inline uint32_t space_graph_get_octant(spatial_coord_t pos,
					      spatial_bounds_t bounds)
{
	spatial_coord_t mid;
	uint32_t octant = 0;

	mid.x = (bounds.min.x + bounds.max.x) / 2;
	mid.y = (bounds.min.y + bounds.max.y) / 2;
	mid.z = (bounds.min.z + bounds.max.z) / 2;

	if (pos.x > mid.x) octant |= 1;	/* X bit */
	if (pos.y > mid.y) octant |= 2;	/* Y bit */
	if (pos.z > mid.z) octant |= 4;	/* Z bit */

	return octant;
}

/*
 * Calculate bounds for a specific octant within parent bounds.
 */
static inline spatial_bounds_t space_graph_octant_bounds(
	spatial_bounds_t parent, uint32_t octant)
{
	spatial_bounds_t child;
	spatial_coord_t mid;

	mid.x = (parent.min.x + parent.max.x) / 2;
	mid.y = (parent.min.y + parent.max.y) / 2;
	mid.z = (parent.min.z + parent.max.z) / 2;

	child.min.x = (octant & 1) ? mid.x : parent.min.x;
	child.min.y = (octant & 2) ? mid.y : parent.min.y;
	child.min.z = (octant & 4) ? mid.z : parent.min.z;

	child.max.x = (octant & 1) ? parent.max.x : mid.x;
	child.max.y = (octant & 2) ? parent.max.y : mid.y;
	child.max.z = (octant & 4) ? parent.max.z : mid.z;

	return child;
}

/*
 * Recursively destroy spatial node and all children.
 */
static void space_graph_destroy_node(spatial_node_t *node)
{
	uint32_t i;

	if (!node)
		return;

	/* Destroy children recursively */
	if (node->children) {
		for (i = 0; i < SPACE_GRAPH_MAX_CHILDREN; i++) {
			if (node->children[i])
				space_graph_destroy_node(node->children[i]);
		}
		free(node->children);
	}

	/* Free object array */
	if (node->objects)
		free(node->objects);

	free(node);
}

/*
 * Create space graph with given world bounds.
 */
space_graph_t *space_graph_create(spatial_bounds_t bounds, uint32_t max_depth)
{
	space_graph_t *graph = (space_graph_t *)malloc(sizeof(space_graph_t));
	if (!graph)
		return NULL;

	graph->root = space_graph_create_node(0, bounds, 0);
	if (!graph->root) {
		free(graph);
		return NULL;
	}

	graph->bounds = bounds;
	graph->max_depth = max_depth;
	graph->node_count = 1;
	graph->total_objects = 0;

	printf("[Space Graph] Created: bounds=(%d,%d,%d)-(%d,%d,%d), depth=%u\n",
	       bounds.min.x, bounds.min.y, bounds.min.z,
	       bounds.max.x, bounds.max.y, bounds.max.z,
	       max_depth);

	return graph;
}

/*
 * Destroy space graph and free all memory.
 */
int space_graph_destroy(space_graph_t *graph)
{
	if (!graph)
		return -1;

	if (graph->root)
		space_graph_destroy_node(graph->root);

	free(graph);

	printf("[Space Graph] Destroyed\n");

	return 0;
}

/*
 * Find leaf node containing coordinate. Creates intermediate nodes as needed.
 */
spatial_node_t *space_graph_find_or_create_leaf(space_graph_t *graph,
						spatial_coord_t pos)
{
	spatial_node_t *current = graph->root;
	uint32_t octant;
	spatial_bounds_t octant_bounds;

	if (!coord_in_bounds(pos, graph->bounds))
		return NULL;

	/* Traverse/create down to leaf */
	while (current->depth < graph->max_depth) {
		octant = space_graph_get_octant(pos, current->bounds);

		if (!current->children[octant]) {
			octant_bounds = space_graph_octant_bounds(
				current->bounds, octant);

			current->children[octant] = space_graph_create_node(
				graph->node_count++, octant_bounds,
				current->depth + 1);

			if (!current->children[octant])
				return NULL;

			current->children[octant]->parent = current;
		}

		current = current->children[octant];
	}

	return current;
}

/*
 * Insert spatial object into graph at its position.
 */
int space_graph_insert_object(space_graph_t *graph, uint32_t obj_id,
			      spatial_coord_t pos)
{
	spatial_node_t *leaf;
	uint32_t **new_objects;

	leaf = space_graph_find_or_create_leaf(graph, pos);
	if (!leaf)
		return -1;

	/* Reallocate object array */
	new_objects = (uint32_t **)realloc(leaf->objects,
		(leaf->object_count + 1) * sizeof(uint32_t));
	if (!new_objects)
		return -1;

	leaf->objects = new_objects;
	leaf->objects[leaf->object_count] = obj_id;
	leaf->object_count++;
	graph->total_objects++;

	return 0;
}

/*
 * Remove spatial object from graph.
 */
int space_graph_remove_object(space_graph_t *graph, uint32_t obj_id,
			      spatial_coord_t pos)
{
	spatial_node_t *leaf;
	uint32_t i;

	leaf = space_graph_find_or_create_leaf(graph, pos);
	if (!leaf || leaf->object_count == 0)
		return -1;

	/* Find and remove object */
	for (i = 0; i < leaf->object_count; i++) {
		if (leaf->objects[i] == obj_id) {
			/* Swap with last object */
			leaf->objects[i] = leaf->objects[leaf->object_count - 1];
			leaf->object_count--;
			graph->total_objects--;

			/* Shrink array if needed */
			if (leaf->object_count > 0) {
				uint32_t **new_objects = (uint32_t **)realloc(
					leaf->objects,
					leaf->object_count * sizeof(uint32_t));
				if (new_objects)
					leaf->objects = new_objects;
			} else {
				free(leaf->objects);
				leaf->objects = NULL;
			}

			return 0;
		}
	}

	return -1;
}

/*
 * Query objects within a region. Recursively traverses relevant nodes.
 */
static int space_graph_query_region_recursive(spatial_node_t *node,
					      spatial_bounds_t query_bounds,
					      uint32_t *results,
					      uint32_t *count,
					      uint32_t max_results)
{
	uint32_t i, j;

	if (!node || *count >= max_results)
		return 0;

	/* Check if node bounds intersect with query bounds */
	if (node->bounds.max.x < query_bounds.min.x ||
	    node->bounds.min.x > query_bounds.max.x ||
	    node->bounds.max.y < query_bounds.min.y ||
	    node->bounds.min.y > query_bounds.max.y ||
	    node->bounds.max.z < query_bounds.min.z ||
	    node->bounds.min.z > query_bounds.max.z)
		return 0;

	/* Add objects from this node */
	for (i = 0; i < node->object_count && *count < max_results; i++) {
		results[(*count)++] = node->objects[i];
	}

	/* Recurse into children */
	if (node->children) {
		for (i = 0; i < SPACE_GRAPH_MAX_CHILDREN; i++) {
			if (node->children[i]) {
				space_graph_query_region_recursive(
					node->children[i], query_bounds,
					results, count, max_results);
			}
		}
	}

	return 0;
}

/*
 * Find all objects within a spatial region.
 */
int space_graph_query_region(space_graph_t *graph,
			     spatial_bounds_t region,
			     uint32_t *results,
			     uint32_t *count)
{
	if (!graph || !results || !count)
		return -1;

	*count = 0;
	space_graph_query_region_recursive(graph->root, region, results, count, 1024);

	return 0;
}

/*
 * Find objects near a position within a radius.
 */
int space_graph_query_nearby(space_graph_t *graph,
			     spatial_coord_t pos,
			     int32_t radius,
			     uint32_t *results,
			     uint32_t *count)
{
	spatial_bounds_t region;

	if (!graph || !results || !count)
		return -1;

	region.min.x = pos.x - radius;
	region.min.y = pos.y - radius;
	region.min.z = pos.z - radius;

	region.max.x = pos.x + radius;
	region.max.y = pos.y + radius;
	region.max.z = pos.z + radius;

	return space_graph_query_region(graph, region, results, count);
}

/*
 * Get statistics about the space graph.
 */
void space_graph_dump_stats(space_graph_t *graph)
{
	if (!graph)
		return;

	printf("[Space Graph Stats]\n");
	printf("  Nodes: %u\n", graph->node_count);
	printf("  Objects: %u\n", graph->total_objects);
	printf("  Max depth: %u\n", graph->max_depth);
	printf("  World bounds: (%d,%d,%d)-(%d,%d,%d)\n",
	       graph->bounds.min.x, graph->bounds.min.y, graph->bounds.min.z,
	       graph->bounds.max.x, graph->bounds.max.y, graph->bounds.max.z);
}
