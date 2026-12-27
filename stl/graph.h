#pragma once

#include "stl/heap_array.h"
#include "stl/id.h"
#include "stl/static_queue.h"
#include "stl/static_stack.h"
#include "stl/static_vector.h"
#include "stl/utility.h"

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

namespace rtw::stl::graph
{

struct VertexId : stl::Id
{};

struct BasicDirectedEdgeAttributes
{
  VertexId to{};
};

struct WeightedDirectedEdgeAttributes : BasicDirectedEdgeAttributes
{
  float weight{1.0F};
};

struct EmptyVertexAttributes
{};

namespace details
{

template <typename, typename... ArgsT>
struct ContainerSelector;

template <typename T>
struct ContainerSelector<T>
{
  // Usage of the std::vector allows to use StaticVector as dependent type,
  // because it is not default constructible without a capacity parameter.
  using vector_type = std::vector<T>;
  using static_vector_type = StaticVector<T>;
  constexpr static bool HAS_COMPILE_TIME_CAPACITY = false;
};

template <typename T, std::size_t CAPACITY>
struct ContainerSelector<T, std::integral_constant<std::size_t, CAPACITY>>
{
  using vector_type = InplaceStaticVector<T, CAPACITY>;
  using static_vector_type = vector_type;
  constexpr static bool HAS_COMPILE_TIME_CAPACITY = true;
};

template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
struct AdjacencyListTraits
{
  template <typename T>
  using vector_type = typename ContainerSelector<T, ArgsT...>::vector_type;
  template <typename T>
  using static_vector_type = typename ContainerSelector<T, ArgsT...>::static_vector_type;

  using edge_container_type = static_vector_type<EdgeAttributesT>;
  using adjacency_list_type = vector_type<edge_container_type>;
  using vertex_attributes_type = static_vector_type<VertexAttributesT>;

  constexpr static bool HAS_COMPILE_TIME_CAPACITY =
      ContainerSelector<EdgeAttributesT, ArgsT...>::HAS_COMPILE_TIME_CAPACITY;
};

} // namespace details

/// @brief A fixed-capacity directed graph with adjacency-list representation.
///
/// Supports both heap-allocated (std::vector) and fully inplace (InplaceStaticVector) storage
/// via the AdjacencyListTraits mechanism. Vertices carry optional user attributes; edges carry
/// at minimum a destination vertex (BasicDirectedEdgeAttributes) and optionally a weight.
///
/// @tparam VertexAttributesT Per-vertex user data (use EmptyVertexAttributes for none).
/// @tparam EdgeAttributesT Per-edge data (must derive from BasicDirectedEdgeAttributes).
/// @tparam AdjacencyListTraitsArgsT Optional compile-time capacity parameter.
///
/// Complexity:
///   - add_vertex: O(1)
///   - add_edge: O(1) amortized
///   - get_edges: O(1)
///   - operator[]: O(1)
template <typename VertexAttributesT, typename EdgeAttributesT = BasicDirectedEdgeAttributes,
          typename... AdjacencyListTraitsArgsT>
class GenericDirectedGraph
{
  using AdjacencyListTraitsType =
      details::AdjacencyListTraits<VertexAttributesT, EdgeAttributesT, AdjacencyListTraitsArgsT...>;

public:
  static_assert(std::is_base_of_v<BasicDirectedEdgeAttributes, EdgeAttributesT>,
                "EdgeAttributesT must derive from BasicDirectedEdgeAttributes");

  using vertex_attributes_type = VertexAttributesT;
  using edge_attributes_type = EdgeAttributesT;
  using size_type = typename AdjacencyListTraitsType::adjacency_list_type::size_type;
  using edge_container_type = typename AdjacencyListTraitsType::edge_container_type;

  constexpr GenericDirectedGraph() noexcept = default;
  constexpr explicit GenericDirectedGraph(const size_type capacity) noexcept : vertex_attributes_{capacity} {}

  constexpr size_type size() const noexcept { return vertex_attributes_.size(); }
  constexpr bool empty() const noexcept { return vertex_attributes_.empty(); }
  constexpr size_type capacity() const noexcept { return vertex_attributes_.capacity(); }

  constexpr VertexId get_first_vertex_id() const noexcept { return VertexId{0U}; }
  constexpr VertexId get_last_vertex_id() const noexcept
  {
    assert(!empty());
    return VertexId{static_cast<VertexId::ID_TYPE>(size() - 1U)};
  }

  template <typename... ArgsT>
  // NOLINTNEXTLINE(bugprone-exception-escape): Heap-backed graphs terminate on allocation failure, like their storage.
  constexpr VertexId add_vertex(ArgsT&&... args) noexcept
  {
    assert(size() < capacity());
    const VertexId vertex_id{static_cast<VertexId::ID_TYPE>(size())};

    if constexpr (AdjacencyListTraitsType::HAS_COMPILE_TIME_CAPACITY)
    {
      adjacency_list_.emplace_back();
    }
    else
    {
      adjacency_list_.emplace_back(capacity());
    }

    vertex_attributes_.emplace_back(std::forward<ArgsT>(args)...);
    return vertex_id;
  }

  template <typename U = vertex_attributes_type, typename = std::enable_if_t<!std::is_same_v<U, EmptyVertexAttributes>>>
  constexpr const vertex_attributes_type& operator[](const VertexId vertex_id) const noexcept
  {
    return vertex_attributes_[vertex_id];
  }

  template <typename U = vertex_attributes_type, typename = std::enable_if_t<!std::is_same_v<U, EmptyVertexAttributes>>>
  constexpr vertex_attributes_type& operator[](const VertexId vertex_id) noexcept
  {
    return at_unsafe(vertex_attributes_, vertex_id);
  }

  constexpr void add_edge(const VertexId from, const VertexId to) noexcept
  {
    at_unsafe(adjacency_list_, from).emplace_back(to);
  }

  template <typename... ArgsT>
  constexpr void add_edge(const VertexId from, const VertexId to, ArgsT&&... args) noexcept
  {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-braces"
    at_unsafe(adjacency_list_, from).emplace_back(edge_attributes_type{to, std::forward<ArgsT>(args)...});
#pragma clang diagnostic pop
  }

  constexpr const edge_container_type& get_edges(const VertexId vertex_id) const noexcept
  {
    return at_unsafe(adjacency_list_, vertex_id);
  }

private:
  typename AdjacencyListTraitsType::adjacency_list_type adjacency_list_;
  typename AdjacencyListTraitsType::vertex_attributes_type vertex_attributes_;
};

using DirectedGraph = GenericDirectedGraph<EmptyVertexAttributes>;

template <std::size_t CAPACITY, typename VertexAttributesT = EmptyVertexAttributes,
          typename EdgeAttributesT = BasicDirectedEdgeAttributes>
using GenericInplaceDirectedGraph =
    GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, std::integral_constant<std::size_t, CAPACITY>>;

template <std::size_t CAPACITY>
using InplaceDirectedGraph = GenericInplaceDirectedGraph<CAPACITY>;

namespace details
{

template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
struct AlgorithmTraits;

template <typename VertexAttributesT, typename EdgeAttributesT>
struct AlgorithmTraits<VertexAttributesT, EdgeAttributesT>
{
  using graph_type = GenericDirectedGraph<VertexAttributesT, EdgeAttributesT>;

  template <typename T>
  using buffer_type = HeapArray<T>;

  template <typename T>
  constexpr static buffer_type<T> make_buffer(const graph_type& graph, const T& value) noexcept
  {
    return buffer_type<T>{graph.size(), value};
  }

  template <typename T>
  using static_vector_type = StaticVector<T>;

  template <typename T>
  constexpr static static_vector_type<T> make_static_vector(const graph_type& graph) noexcept
  {
    return static_vector_type<T>{graph.size()};
  }

  template <typename T>
  using bfs_queue_type = StaticQueue<T>;

  template <typename T>
  constexpr static bfs_queue_type<T> make_bfs_queue(const graph_type& graph) noexcept
  {
    return bfs_queue_type<T>{graph.size()};
  }

  template <typename T>
  using dfs_stack_type = StaticStack<T>;

  template <typename T>
  constexpr static dfs_stack_type<T> make_dfs_stack(const graph_type& graph) noexcept
  {
    return dfs_stack_type<T>{graph.size()};
  }
};

template <typename VertexAttributesT, typename EdgeAttributesT, std::size_t CAPACITY>
struct AlgorithmTraits<VertexAttributesT, EdgeAttributesT, std::integral_constant<std::size_t, CAPACITY>>
{
  using graph_type =
      GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, std::integral_constant<std::size_t, CAPACITY>>;

  template <typename T>
  using buffer_type = std::array<T, CAPACITY>;

  template <typename T>
  constexpr static buffer_type<T> make_buffer(const graph_type& /*graph*/, const T& value) noexcept
  {
    buffer_type<T> buffer{};
    std::fill(buffer.begin(), buffer.end(), value);
    return buffer;
  }

  template <typename T>
  using static_vector_type = InplaceStaticVector<T, CAPACITY>;

  template <typename T>
  constexpr static static_vector_type<T> make_static_vector(const graph_type& /*graph*/) noexcept
  {
    return static_vector_type<T>{};
  }

  template <typename T>
  using bfs_queue_type = InplaceStaticQueue<T, CAPACITY>;

  template <typename T>
  constexpr static bfs_queue_type<T> make_bfs_queue(const graph_type& /*graph*/) noexcept
  {
    return bfs_queue_type<T>{};
  }

  template <typename T>
  using dfs_stack_type = InplaceStaticStack<T, CAPACITY>;

  template <typename T>
  constexpr static dfs_stack_type<T> make_dfs_stack(const graph_type& /*graph*/) noexcept
  {
    return dfs_stack_type<T>{};
  }
};

} // namespace details

/// @brief Detects cycles in a directed graph using Kahn's algorithm (BFS-based).
/// @param[in] graph The directed graph to check.
/// @return true if the graph contains a cycle.
/// @note Complexity: O(V + E) time, O(V) space.
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline bool has_cycle_bfs(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;

  auto in_degree = AlgorithmTraits::template make_buffer<std::int32_t>(graph, 0);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    const auto& edges = graph.get_edges(u);
    for (const auto& edge : edges)
    {
      ++at_unsafe(in_degree, edge.to);
    }
  }

  auto bfs_queue = AlgorithmTraits::template make_bfs_queue<VertexId>(graph);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    if (at_unsafe(in_degree, u) == 0)
    {
      bfs_queue.push(u);
    }
  }

  while (!bfs_queue.empty())
  {
    VertexId u{};
    bfs_queue.pop(u);

    const auto& edges = graph.get_edges(u);
    for (const auto& edge : edges)
    {
      --at_unsafe(in_degree, edge.to);
      if (at_unsafe(in_degree, edge.to) == 0)
      {
        bfs_queue.push(edge.to);
      }
    }
  }

  return std::any_of(in_degree.begin(), in_degree.end(), [](const auto degree) { return degree > 0; });
}

enum class VisitState : std::uint8_t
{
  UNVISITED = 0U,
  VISITING,
  VISITED,
};

/// @brief Detects cycles in a directed graph using recursive DFS with 3-color marking.
/// @param[in] graph The directed graph to check.
/// @return true if the graph contains a cycle.
/// @note Complexity: O(V + E) time, O(V) space (plus recursion stack depth up to O(V)).
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline bool
has_cycle_dfs_recursive(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;
  using Graph = typename AlgorithmTraits::graph_type;
  using States = typename AlgorithmTraits::template buffer_type<VisitState>;

  const auto has_cycle_dfs = [](States& states, const Graph& g, const VertexId u, const auto& has_cycle_dfs_ref) -> bool
  {
    at_unsafe(states, u) = VisitState::VISITING;

    const auto& edges = g.get_edges(u);
    for (const auto& edge : edges)
    {
      const auto v = edge.to;
      if (at_unsafe(states, v) == VisitState::VISITING)
      {
        return true;
      }

      if (at_unsafe(states, v) == VisitState::UNVISITED)
      {
        if (has_cycle_dfs_ref(states, g, v, has_cycle_dfs_ref))
        {
          return true;
        }
      }
    }

    at_unsafe(states, u) = VisitState::VISITED;
    return false;
  };

  auto visit_states = AlgorithmTraits::template make_buffer<VisitState>(graph, VisitState::UNVISITED);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    if (at_unsafe(visit_states, u) == VisitState::UNVISITED)
    {
      if (has_cycle_dfs(visit_states, graph, u, has_cycle_dfs))
      {
        return true;
      }
    }
  }

  return false;
}

/// @brief Detects cycles in a directed graph using iterative DFS with explicit stack.
/// @param[in] graph The directed graph to check.
/// @return true if the graph contains a cycle.
/// @note Complexity: O(V + E) time, O(V) space.
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline bool
has_cycle_dfs_iterative(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;

  struct VertexSearchAttributes
  {
    VisitState state{VisitState::UNVISITED};
    bool on_stack{false};
  };

  struct VertexSearchState
  {
    VertexId vertex_id{};
    std::size_t next_neighbor_index{0U};
  };

  auto attributes = AlgorithmTraits::template make_buffer<VertexSearchAttributes>(graph, VertexSearchAttributes{});
  auto dfs_stack = AlgorithmTraits::template make_dfs_stack<VertexSearchState>(graph);
  for (auto start_u = graph.get_first_vertex_id(); start_u <= graph.get_last_vertex_id(); ++start_u)
  {
    if (at_unsafe(attributes, start_u).state != VisitState::UNVISITED)
    {
      continue;
    }

    at_unsafe(attributes, start_u).state = VisitState::VISITING;
    at_unsafe(attributes, start_u).on_stack = true;

    dfs_stack.clear();
    dfs_stack.push(VertexSearchState{start_u, 0U});

    while (!dfs_stack.empty())
    {
      auto& top = dfs_stack.top();
      const auto& edges = graph.get_edges(top.vertex_id);

      if (top.next_neighbor_index < edges.size())
      {
        const auto v = at_unsafe(edges, top.next_neighbor_index).to;
        ++top.next_neighbor_index;

        if ((at_unsafe(attributes, v).state == VisitState::VISITING) && at_unsafe(attributes, v).on_stack)
        {
          return true;
        }

        if (at_unsafe(attributes, v).state == VisitState::UNVISITED)
        {
          at_unsafe(attributes, v).state = VisitState::VISITING;
          at_unsafe(attributes, v).on_stack = true;
          dfs_stack.push(VertexSearchState{v, 0U});
        }
      }
      else
      {
        // All neighbors are visited.
        at_unsafe(attributes, top.vertex_id).on_stack = false;
        at_unsafe(attributes, top.vertex_id).state = VisitState::VISITED;
        dfs_stack.pop();
      }
    }
  }

  return false;
}

/// @brief Computes a topological ordering using Kahn's algorithm (BFS-based).
/// @param[in] graph The directed graph to sort.
/// @return Topological order, or std::nullopt if the graph has a cycle.
/// @note Complexity: O(V + E) time, O(V) space.
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline std::optional<typename details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT,
                                                       ArgsT...>::template static_vector_type<VertexId>>
topological_sort_bfs(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;

  auto in_degree = AlgorithmTraits::template make_buffer<std::int32_t>(graph, 0);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    const auto& edges = graph.get_edges(u);
    for (const auto& edge : edges)
    {
      ++at_unsafe(in_degree, edge.to);
    }
  }

  auto bfs_queue = AlgorithmTraits::template make_bfs_queue<VertexId>(graph);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    if (at_unsafe(in_degree, u) == 0)
    {
      bfs_queue.push(u);
    }
  }

  auto result = AlgorithmTraits::template make_static_vector<VertexId>(graph);
  while (!bfs_queue.empty())
  {
    VertexId u{};
    bfs_queue.pop(u);
    result.push_back(u);

    const auto& edges = graph.get_edges(u);
    for (const auto& edge : edges)
    {
      --at_unsafe(in_degree, edge.to);
      if (at_unsafe(in_degree, edge.to) == 0)
      {
        bfs_queue.push(edge.to);
      }
    }
  }

  if (result.size() != graph.size())
  {
    return std::nullopt; // Graph has a cycle.
  }

  return result;
}

/// @brief Computes a topological ordering using recursive DFS with 3-color marking.
/// @param[in] graph The directed graph to sort.
/// @return Topological order, or std::nullopt if the graph has a cycle.
/// @note Complexity: O(V + E) time, O(V) space (plus recursion stack depth up to O(V)).
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline std::optional<typename details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT,
                                                       ArgsT...>::template static_vector_type<VertexId>>
topological_sort_dfs_recursive(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;
  using Graph = typename AlgorithmTraits::graph_type;
  using States = typename AlgorithmTraits::template buffer_type<VisitState>;
  using ResultVector = typename AlgorithmTraits::template static_vector_type<VertexId>;

  const auto has_cycle_dfs = [](ResultVector& result, States& states, const Graph& g, const VertexId u,
                                const auto& has_cycle_dfs_ref) -> bool
  {
    at_unsafe(states, u) = VisitState::VISITING;

    const auto& edges = g.get_edges(u);
    for (const auto& edge : edges)
    {
      const auto v = edge.to;
      if (at_unsafe(states, v) == VisitState::VISITING)
      {
        return true;
      }

      if (at_unsafe(states, v) == VisitState::UNVISITED)
      {
        if (has_cycle_dfs_ref(result, states, g, v, has_cycle_dfs_ref))
        {
          return true;
        }
      }
    }

    at_unsafe(states, u) = VisitState::VISITED;
    result.push_back(u);
    return false;
  };

  auto result = AlgorithmTraits::template make_static_vector<VertexId>(graph);
  auto visit_states = AlgorithmTraits::template make_buffer<VisitState>(graph, VisitState::UNVISITED);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    if (at_unsafe(visit_states, u) == VisitState::UNVISITED)
    {
      if (has_cycle_dfs(result, visit_states, graph, u, has_cycle_dfs))
      {
        return std::nullopt;
      }
    }
  }

  std::reverse(result.begin(), result.end());
  return result;
}

/// @brief Computes a topological ordering using iterative DFS with explicit stack.
/// @param[in] graph The directed graph to sort.
/// @return Topological order, or std::nullopt if the graph has a cycle.
/// @note Complexity: O(V + E) time, O(V) space.
template <typename VertexAttributesT, typename EdgeAttributesT, typename... ArgsT>
inline std::optional<typename details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT,
                                                       ArgsT...>::template static_vector_type<VertexId>>
topological_sort_dfs_iterative(const GenericDirectedGraph<VertexAttributesT, EdgeAttributesT, ArgsT...>& graph) noexcept
{
  using AlgorithmTraits = details::AlgorithmTraits<VertexAttributesT, EdgeAttributesT, ArgsT...>;

  struct VertexSearchAttributes
  {
    VertexId vertex_id{};
    std::size_t next_neighbor_index{0U};
  };

  auto result = AlgorithmTraits::template make_static_vector<VertexId>(graph);
  auto visit_states = AlgorithmTraits::template make_buffer<VisitState>(graph, VisitState::UNVISITED);
  auto dfs_stack = AlgorithmTraits::template make_dfs_stack<VertexSearchAttributes>(graph);
  for (auto u = graph.get_first_vertex_id(); u <= graph.get_last_vertex_id(); ++u)
  {
    if (at_unsafe(visit_states, u) != VisitState::UNVISITED)
    {
      continue;
    }

    dfs_stack.clear();
    dfs_stack.push(VertexSearchAttributes{u, 0U});
    at_unsafe(visit_states, u) = VisitState::VISITING;

    while (!dfs_stack.empty())
    {
      auto& top = dfs_stack.top();
      const auto& edges = graph.get_edges(top.vertex_id);

      if (top.next_neighbor_index < edges.size())
      {
        const auto v = at_unsafe(edges, top.next_neighbor_index).to;
        ++top.next_neighbor_index;

        if (at_unsafe(visit_states, v) == VisitState::VISITING)
        {
          return std::nullopt; // Graph has a cycle.
        }

        if (at_unsafe(visit_states, v) == VisitState::UNVISITED)
        {
          at_unsafe(visit_states, v) = VisitState::VISITING;
          dfs_stack.push(VertexSearchAttributes{v, 0U});
        }
      }
      else
      {
        at_unsafe(visit_states, top.vertex_id) = VisitState::VISITED;
        result.push_back(top.vertex_id);
        dfs_stack.pop();
      }
    }
  }

  std::reverse(result.begin(), result.end());
  return result;
}

} // namespace rtw::stl::graph
