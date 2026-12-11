#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "Graph.h"

MSTResult minimumSpanningTree(const Graph& graph);

PathResult shortestPath(const Graph& graph, int source, int target);

#endif // ALGORITHMS_H