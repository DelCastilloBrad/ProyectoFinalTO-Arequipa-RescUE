#pragma once
#include <algorithm>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <vector>

namespace are {
// Grafo genérico no dirigido. La clave secundaria hace deterministas los empates.
template <class Key, class Cost = int> class WeightedGraph {
  public:
    struct Path {
        Cost cost{};
        std::vector<Key> nodes;
    };
    void addNode(const Key &key) {
        adjacency.try_emplace(key);
    }
    void addEdge(const Key &a, const Key &b, Cost cost) {
        if (cost <= 0 || !adjacency.count(a) || !adjacency.count(b) || a == b)
            throw std::invalid_argument("Arista inválida");
        adjacency.at(a).push_back({b, cost});
        adjacency.at(b).push_back({a, cost});
        std::sort(adjacency[a].begin(), adjacency[a].end());
        std::sort(adjacency[b].begin(), adjacency[b].end());
    }
    std::optional<Path> shortestPath(const Key &origin, const Key &destination) const {
        if (!adjacency.count(origin) || !adjacency.count(destination))
            throw std::invalid_argument("Nodo inexistente");
        using Entry = std::pair<Cost, Key>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
        std::map<Key, Cost> distance;
        std::map<Key, Key> previous;
        distance[origin] = 0;
        pending.push({0, origin});
        while (!pending.empty()) {
            auto [cost, node] = pending.top();
            pending.pop();
            if (cost != distance.at(node))
                continue;
            if (node == destination)
                break;
            for (const auto &[neighbor, weight] : adjacency.at(node)) {
                if (cost > std::numeric_limits<Cost>::max() - weight)
                    throw std::overflow_error("Costo de ruta fuera de rango");
                Cost next = cost + weight;
                if (!distance.count(neighbor) || next < distance.at(neighbor)) {
                    distance[neighbor] = next;
                    previous[neighbor] = node;
                    pending.push({next, neighbor});
                }
            }
        }
        if (!distance.count(destination))
            return std::nullopt;
        Path result;
        result.cost = distance.at(destination);
        Key cursor = destination;
        for (;;) {
            result.nodes.push_back(cursor);
            if (cursor == origin)
                break;
            cursor = previous.at(cursor);
        }
        std::reverse(result.nodes.begin(), result.nodes.end());
        return result;
    }

  private:
    std::map<Key, std::vector<std::pair<Key, Cost>>> adjacency;
};
} // namespace are
