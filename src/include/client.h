#ifndef CLIENT_H
#define CLIENT_H

#include <iostream>
#include <utility>
#include <vector>
#include <set>
#include <cstdlib>
#include <ctime>

extern int rows;         // The count of rows of the game map.
extern int columns;      // The count of columns of the game map.
extern int total_mines;  // The count of mines of the game map.

// You MUST NOT use any other external variables except for rows, columns and total_mines.

// Internal state for the client
std::vector<std::vector<char>> client_map;  // Current view of the map
int client_visited_count;
int client_marked_count;

/**
 * @brief The definition of function Execute(int, int, bool)
 *
 * @details This function is designed to take a step when player the client's (or player's) role, and the implementation
 * of it has been finished by TA. (I hope my comments in code would be easy to understand T_T) If you do not understand
 * the contents, please ask TA for help immediately!!!
 *
 * @param r The row coordinate (0-based) of the block to be visited.
 * @param c The column coordinate (0-based) of the block to be visited.
 * @param type The type of operation to a certain block.
 * If type == 0, we'll execute VisitBlock(row, column).
 * If type == 1, we'll execute MarkMine(row, column).
 * If type == 2, we'll execute AutoExplore(row, column).
 * You should not call this function with other type values.
 */
void Execute(int r, int c, int type);

/**
 * @brief The definition of function InitGame()
 *
 * @details This function is designed to initialize the game. It should be called at the beginning of the game, which
 * will read the scale of the game map and the first step taken by the server (see README).
 */
void InitGame() {
  // Initialize all your global variables
  client_map.clear();
  client_map.resize(rows, std::vector<char>(columns, '?'));
  client_visited_count = 0;
  client_marked_count = 0;

  int first_row, first_column;
  std::cin >> first_row >> first_column;
  Execute(first_row, first_column, 0);
}

/**
 * @brief The definition of function ReadMap()
 *
 * @details This function is designed to read the game map from stdin when playing the client's (or player's) role.
 * Since the client (or player) can only get the limited information of the game map, so if there is a 3 * 3 map as
 * above and only the block (2, 0) has been visited, the stdin would be
 *     ???
 *     12?
 *     01?
 */
void ReadMap() {
  for (int i = 0; i < rows; i++) {
    std::string line;
    std::cin >> line;
    for (int j = 0; j < columns; j++) {
      client_map[i][j] = line[j];
    }
  }
}

/**
 * @brief The definition of function Decide()
 *
 * @details This function is designed to decide the next step when playing the client's (or player's) role. Open up your
 * mind and make your decision here! Caution: you can only execute once in this function.
 */
void Decide() {
  int dr[] = {-1, -1, -1, 0, 0, 1, 1, 1};
  int dc[] = {-1, 0, 1, -1, 1, -1, 0, 1};

  // Mark cells we know are mines based on constraints
  std::vector<std::pair<int, int>> cells_to_mark;
  std::set<std::pair<int, int>> safe_cells;

  // First pass: identify certain mines and safe cells
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      // Only process visited cells with numbers
      if (client_map[i][j] >= '0' && client_map[i][j] <= '8') {
        int mine_count = client_map[i][j] - '0';
        int unknown_count = 0;
        int marked_count = 0;
        std::vector<std::pair<int, int>> unknown_cells;

        // Count adjacent cells
        for (int k = 0; k < 8; k++) {
          int ni = i + dr[k];
          int nj = j + dc[k];
          if (ni >= 0 && ni < rows && nj >= 0 && nj < columns) {
            if (client_map[ni][nj] == '?') {
              unknown_count++;
              unknown_cells.push_back({ni, nj});
            } else if (client_map[ni][nj] == '@') {
              marked_count++;
            }
          }
        }

        // If remaining unknown cells must all be mines, mark them
        if (unknown_count > 0 && marked_count + unknown_count == mine_count) {
          for (auto &cell : unknown_cells) {
            cells_to_mark.push_back(cell);
          }
        }

        // If all mines are marked, adjacent unknowns are safe
        if (marked_count == mine_count && unknown_count > 0) {
          for (auto &cell : unknown_cells) {
            safe_cells.insert(cell);
          }
        }
      }
    }
  }

  // Mark a mine if we found one
  if (!cells_to_mark.empty()) {
    Execute(cells_to_mark[0].first, cells_to_mark[0].second, 1);
    return;
  }

  // Visit a safe cell if we found one
  if (!safe_cells.empty()) {
    auto cell = *safe_cells.begin();
    Execute(cell.first, cell.second, 0);
    return;
  }

  // Try auto-explore on cells where all adjacent mines are marked
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      if (client_map[i][j] >= '0' && client_map[i][j] <= '8') {
        int mine_count = client_map[i][j] - '0';
        int unknown_count = 0;
        int marked_count = 0;

        for (int k = 0; k < 8; k++) {
          int ni = i + dr[k];
          int nj = j + dc[k];
          if (ni >= 0 && ni < rows && nj >= 0 && nj < columns) {
            if (client_map[ni][nj] == '?') {
              unknown_count++;
            } else if (client_map[ni][nj] == '@') {
              marked_count++;
            }
          }
        }

        if (marked_count == mine_count && unknown_count > 0) {
          Execute(i, j, 2);  // AutoExplore
          return;
        }
      }
    }
  }

  // Advanced strategy: find cells adjacent to numbers with lowest probability of being mines
  double min_prob = 2.0;
  int best_r = -1, best_c = -1;

  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      if (client_map[i][j] == '?') {
        // Calculate probability based on adjacent numbers
        int constraint_count = 0;
        double prob_sum = 0.0;

        for (int k = 0; k < 8; k++) {
          int ni = i + dr[k];
          int nj = j + dc[k];
          if (ni >= 0 && ni < rows && nj >= 0 && nj < columns) {
            if (client_map[ni][nj] >= '0' && client_map[ni][nj] <= '8') {
              int mine_count = client_map[ni][nj] - '0';
              int unknown_count = 0;
              int marked_count = 0;

              for (int m = 0; m < 8; m++) {
                int nni = ni + dr[m];
                int nnj = nj + dc[m];
                if (nni >= 0 && nni < rows && nnj >= 0 && nnj < columns) {
                  if (client_map[nni][nnj] == '?') {
                    unknown_count++;
                  } else if (client_map[nni][nnj] == '@') {
                    marked_count++;
                  }
                }
              }

              if (unknown_count > 0) {
                double prob = (double)(mine_count - marked_count) / unknown_count;
                prob_sum += prob;
                constraint_count++;
              }
            }
          }
        }

        if (constraint_count > 0) {
          double avg_prob = prob_sum / constraint_count;
          if (avg_prob < min_prob) {
            min_prob = avg_prob;
            best_r = i;
            best_c = j;
          }
        }
      }
    }
  }

  if (best_r != -1) {
    Execute(best_r, best_c, 0);
    return;
  }

  // Last resort: visit any unknown cell (prefer corners/edges)
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      if (client_map[i][j] == '?') {
        Execute(i, j, 0);
        return;
      }
    }
  }
}

#endif