#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

using Vertex = std::uint32_t;
using EdgeId = std::uint32_t;
using Edge = std::pair<Vertex, Vertex>;

struct HalfEdge {
    Vertex to;
    EdgeId id;
};

struct CsrAdjacency {
    std::vector<std::size_t> offsets;
    std::vector<HalfEdge> edges;

    std::size_t degree(Vertex v) const noexcept {
        return offsets[v + 1] - offsets[v];
    }
};

enum class EulerianType {
    None,
    Trail,
    Circuit
};

struct EulerianResult {
    EulerianType type;
    std::vector<Vertex> path;
};

#define ll long long

class SimpleGraph {
private:
    Vertex vertex_count_;
    std::vector<Edge> edges_;

public:
    SimpleGraph(Vertex vertex_count, std::vector<Edge> raw_edges)
        : vertex_count_(vertex_count), edges_(std::move(raw_edges)) {
            
        for (auto& [v, w] : edges_) {
            if (v >= vertex_count_ || w >= vertex_count_) {
                throw std::out_of_range("Edge endpoint out of vertex bounds.");
            }
            if (v == w) {
                throw std::invalid_argument("Self-loops are not allowed in a simple graph.");
            }
            if (v > w) {
                std::swap(v, w);
            }
        }

        std::sort(edges_.begin(), edges_.end());
        edges_.erase(std::unique(edges_.begin(), edges_.end()), edges_.end());
    }

    Vertex vertexCount() const noexcept {
        return vertex_count_;
    }

    std::size_t edgeCount() const noexcept {
        return edges_.size();
    }

    std::vector<uint8_t> getAdjacencyMatrix() const {
        const std::size_t n = static_cast<std::size_t>(vertex_count_);
        std::vector<uint8_t> matrix(n * n, 0);

        for (const auto& [v, w] : edges_) {
            matrix[static_cast<std::size_t>(v) * n + w] = 1;
            matrix[static_cast<std::size_t>(w) * n + v] = 1;
        }

        return matrix;
    }

    std::vector<uint8_t> getIncidenceMatrix() const {
        const std::size_t n = static_cast<std::size_t>(vertex_count_);
        const std::size_t m = edges_.size();
        std::vector<std::uint8_t> matrix(n * m, 0);

        for (std::size_t e = 0; e < m; e++) {
            const auto& [v, w] = edges_[e];
            matrix[static_cast<std::size_t>(v) * m + e] = 1;
            matrix[static_cast<std::size_t>(w) * m + e] = 1;
        }

        return matrix;
    }

    CsrAdjacency getCsrAdjacency() const {
        const std::size_t n = static_cast<std::size_t>(vertex_count_);
        const std::size_t m = edges_.size();

        CsrAdjacency csr;
        csr.offsets.assign(n + 1, 0);

        for (const auto& [v, w] : edges_) {
            ++csr.offsets[static_cast<std::size_t>(v) + 1];
            ++csr.offsets[static_cast<std::size_t>(w) + 1];
        }

        for (std::size_t i = 1; i <= n; ++i) {
            csr.offsets[i] += csr.offsets[i - 1];
        }

        csr.edges.resize(2 * m);
        std::vector<std::size_t> write_cursor(csr.offsets.begin(), csr.offsets.end() + n);

        for (std::size_t e = 0; e < m; ++e) {
            const auto& [v, w] = edges_[e];
            const EdgeId edge_id = static_cast<EdgeId>(e);
            csr.edges[write_cursor[v]++] = HalfEdge{w, edge_id};
            csr.edges[write_cursor[w]++] = HalfEdge{v, edge_id};
        }

        return csr;
    }

    EulerianResult findEulerianPath() const {
        const std::size_t m = edges_.size();
        if (m == 0) {
            return {EulerianType::Circuit, {}};
        }

        const CsrAdjacency csr = getCsrAdjacency();
        constexpr Vertex kNoVertex = std::numeric_limits<Vertex>::max();

        Vertex start_vertex = kNoVertex;
        std::size_t odd_degree_count = 0;

        for (Vertex v = 0; v < vertex_count_; ++v) {
            const std::size_t deg = csr.degree(v);
            if (deg > 0 && start_vertex == kNoVertex) {
                start_vertex = v;
            }
            if ((deg & 1U) == 1U) {
                ++odd_degree_count;
                start_vertex = v;
            }
        }

        if (odd_degree_count != 0 && odd_degree_count != 2) {
            return {EulerianType::None, {}};
        }

        std::vector<std::size_t> head(csr.offsets.begin(), csr.offsets.begin() + vertex_count_);
        std::vector<std::uint8_t> used_edge(m, 0);

        std::vector<Vertex> stack;
        stack.reserve(m + 1);

        std::vector<Vertex> path;
        path.reserve(m + 1);

        stack.push_back(start_vertex);
        while (!stack.empty()) {
            const Vertex v = stack.back();
            std::size_t& idx = head[v];
            const std::size_t end = csr.offsets[static_cast<std::size_t>(v) + 1];

            while (idx < end && used_edge[csr.edges[idx].id]) {
                ++idx;
            }

            if (idx < end) {
                const HalfEdge he = csr.edges[idx++];
                used_edge[he.id] = 1;
                stack.push_back(he.to);
            } else {
                path.push_back(v);
                stack.pop_back();
            }
        }

        if (path.size() != m + 1) {
            return {EulerianType::None, {}};
        }

        std::reverse(path.begin(), path.end());
        const EulerianType type = (odd_degree_count == 0) ? EulerianType::Circuit : EulerianType::Trail;
        return {type, std::move(path)};
    }
};

void printAdjacencyMatrix(const SimpleGraph& g) {
    const auto matrix = g.getAdjacencyMatrix();
    const std::size_t n = g.vertexCount();

    std::cout << "\nAdjacency Matrix:\n";
    for (std::size_t i = 0; i < n; ++i) {
        std::cout << '[';
        for (std::size_t j = 0; j < n; ++j) {
            std::cout << static_cast<int>(matrix[i * n + j]) << (j + 1 < n ? "\t" : ""); 
        }
        std::cout << "]\n";
    }
}


void printIncidenceMatrix(const SimpleGraph& g) {
    const auto matrix = g.getIncidenceMatrix();
    const std::size_t n = g.vertexCount();
    const std::size_t m = g.edgeCount();

    std::cout << "\nIncidence Matrix:\n";
    for (std::size_t i = 0; i < n; ++i) {
        std::cout << '[';
        for (std::size_t j = 0; j < m; ++j) {
            std::cout << static_cast<int>(matrix[i * m + j]) << (j + 1 < m ? "\t" : "");
        }
        std::cout << "]\n";
    }
}

void printAdjacencyList(const SimpleGraph& g) {
    const auto csr = g.getCsrAdjacency();
    const Vertex n = g.vertexCount();

    std::cout << "\nAdjacency List (CSR):\n";
    for (Vertex v = 0; v < n; ++v) {
        std::cout << (v + 1) << " -> ";
        for (std::size_t idx = csr.offsets[v]; idx < csr.offsets[static_cast<std::size_t>(v) + 1]; ++idx) {
            std::cout << (csr.edges[idx].to + 1) << " -> ";
        }
        std::cout << "NULL\n";
    }
}

void printEulerianResult(const EulerianResult& result) {
    if (result.type == EulerianType::None) {
        std::cout << "\nNo Eulerian circuit or trail exists.\n";
        return;
    }

    if (result.path.empty()) {
        std::cout << "\nGraph has no edges (trivial Eulerian circuit).\n";
        return;
    }

    std::cout << (result.type == EulerianType::Circuit ? "\nEulerian Circuit:\n" : "\nEulerian Trail:\n");
    for (std::size_t i = 0; i < result.path.size(); ++i) {
        std::cout << (result.path[i] + 1) << (i + 1 < result.path.size() ? " -> " : "\n");
    }
}

int main() {
    std::int64_t n_input = 0;
    std::int64_t m_input = 0;
    
    std::cout << "Enter the number of vertices: ";
    if (!(std::cin >> n_input) || n_input < 0 || n_input > std::numeric_limits<Vertex>::max()) {
        std::cerr << "Invalid number of vertices.\n";
        return 1;
    }

    std::cout << "Enter the number of edges: ";
    if (!(std::cin >> m_input) || m_input < 0 || (n_input == 0 && m_input > 0)) {
        std::cerr << "Invalid number of edges.\n";
        return 1;
    }

    const Vertex n = static_cast<Vertex>(n_input);
    const std::size_t m = static_cast<std::size_t>(m_input);

    std::vector<Edge> edges;
    edges.reserve(m);

    std::cout << '\n';
    for (std::size_t i = 0; i < m; ++i) {
        std::int64_t v_input = 0;
        std::int64_t w_input = 0;
        std::cout << "Enter edge " << (i + 1) << ": ";

        if (!(std::cin >> v_input >> w_input)) {
            std::cerr << "Malformed input. Aborting.\n";
            return 1;
        }

        if (v_input < 1 || v_input > n_input || w_input < 1 || w_input > n_input || v_input == w_input) {
            std::cout << "Invalid edge (use distinct vertices in 1 .." << n << ").\n";
            --i;
            continue; 
        }

        edges.emplace_back(static_cast<Vertex>(v_input - 1), static_cast<Vertex>(w_input - 1));
    }

    try {
        const SimpleGraph graph(n, std::move(edges));

        printAdjacencyList(graph);
        printAdjacencyMatrix(graph);
        printIncidenceMatrix(graph);
        printEulerianResult(graph.findEulerianPath());
    } catch (const std::exception& ex) {
        std::cerr << "Graph construction error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}