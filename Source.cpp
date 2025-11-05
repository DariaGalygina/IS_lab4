#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <sstream>
#include <cmath>

using namespace std;

class InfectionGame {
private:
    vector<vector<int>> board;
    int size;

public:
    InfectionGame(int n = 6) : size(n) {
        board.resize(size, vector<int>(size, 0));
        // Начальная расстановка согласно спецификации
        board[0][0] = 1;
        board[0][size - 1] = 2;
        board[size - 1][0] = 2;
        board[size - 1][size - 1] = 1;
    }

    // Конвертация координат (a1 -> 0,0)
    pair<int, int> parseCoordinate(const string& coord) const {
        if (coord.length() < 2) return { -1, -1 };
        int col = coord[0] - 'a';
        int row = coord[1] - '1';
        return { row, col };
    }

    string formatCoordinate(int row, int col) const {
        string result;
        result += char('a' + col);
        result += char('1' + row);
        return result;
    }

    void printBoard() const {
        // Заголовок
        cout << "  ";
        for (char c = 'a'; c < 'a' + size; c++) {
            cout << c << " ";
        }
        cout << endl;

        for (int i = 0; i < size; i++) {
            cout << (i + 1) << " ";
            for (int j = 0; j < size; j++) {
                cout << board[i][j];
                if (j < size - 1) cout << " ";
            }
            cout << endl;
        }
    }

    int getDistance(int r1, int c1, int r2, int c2) const {
        return max(abs(r1 - r2), abs(c1 - c2));
    }

    bool isValidMove(int from_r, int from_c, int to_r, int to_c, int player) const {
        // Проверка границ
        if (from_r < 0 || from_r >= size || from_c < 0 || from_c >= size ||
            to_r < 0 || to_r >= size || to_c < 0 || to_c >= size) {
            return false;
        }

        // Начальная клетка должна содержать фишку игрока
        if (board[from_r][from_c] != player) {
            return false;
        }

        // Конечная клетка должна быть пустой
        if (board[to_r][to_c] != 0) {
            return false;
        }

        int distance = getDistance(from_r, from_c, to_r, to_c);

        // Допустимые расстояния: 1 (клонирование) или 2 (перемещение)
        if (distance != 1 && distance != 2) {
            return false;
        }

        return true;
    }

    void makeMove(int from_r, int from_c, int to_r, int to_c, int player) {
        if (!isValidMove(from_r, from_c, to_r, to_c, player)) {
            return;
        }

        int distance = getDistance(from_r, from_c, to_r, to_c);

        if (distance == 1) {
            // Клонирование - исходная фишка остается
            board[to_r][to_c] = player;
        }
        else if (distance == 2) {
            // Перемещение - исходная фишка убирается
            board[from_r][from_c] = 0;
            board[to_r][to_c] = player;
        }

        // Распространение инфекции на соседей
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int nr = to_r + dr;
                int nc = to_c + dc;
                if (nr >= 0 && nr < size && nc >= 0 && nc < size) {
                    if (board[nr][nc] != 0) {
                        board[nr][nc] = player;
                    }
                }
            }
        }
    }

    struct Move {
        int from_r, from_c, to_r, to_c;
    };

    vector<Move> getValidMoves(int player) const {
        vector<Move> moves;

        for (int from_r = 0; from_r < size; from_r++) {
            for (int from_c = 0; from_c < size; from_c++) {
                if (board[from_r][from_c] == player) {
                    // Проверяем все возможные целевые клетки
                    for (int to_r = 0; to_r < size; to_r++) {
                        for (int to_c = 0; to_c < size; to_c++) {
                            if (isValidMove(from_r, from_c, to_r, to_c, player)) {
                                moves.push_back({ from_r, from_c, to_r, to_c });
                            }
                        }
                    }
                }
            }
        }

        return moves;
    }

    bool isGameOver() const {
        return getValidMoves(1).empty() && getValidMoves(2).empty();
    }

    int evaluate() const {
        int score1 = 0, score2 = 0;
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                if (board[i][j] == 1) score1++;
                else if (board[i][j] == 2) score2++;
            }
        }
        return score1 - score2;
    }

    int evaluateAdvanced(int player) const {
        int score = 0;

        // Базовая оценка по количеству фишек
        int myPieces = 0, oppPieces = 0;
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                if (board[i][j] == player) myPieces++;
                else if (board[i][j] == 3 - player) oppPieces++;
            }
        }
        score += (myPieces - oppPieces) * 10;

        // Мобильность - количество доступных ходов
        int myMobility = getValidMoves(player).size();
        int oppMobility = getValidMoves(3 - player).size();
        score += (myMobility - oppMobility) * 3;

        // Контроль центра
        int centerControl = 0;
        for (int i = size / 3; i < 2 * size / 3; i++) {
            for (int j = size / 3; j < 2 * size / 3; j++) {
                if (board[i][j] == player) centerControl++;
                else if (board[i][j] == 3 - player) centerControl--;
            }
        }
        score += centerControl * 2;

        return score;
    }

    // Минимакс с альфа-бета отсечением
    int minimax(int depth, bool maximizingPlayer, int alpha, int beta, int currentPlayer) {
        if (depth == 0 || isGameOver()) {
            return evaluateAdvanced(maximizingPlayer ? 1 : 2);
        }

        auto moves = getValidMoves(currentPlayer);

        if (moves.empty()) {
            // Если нет ходов, передаем ход противнику
            return minimax(depth - 1, !maximizingPlayer, alpha, beta, 3 - currentPlayer);
        }

        if (maximizingPlayer) {
            int maxEval = numeric_limits<int>::min();
            for (const auto& move : moves) {
                InfectionGame nextState = *this;
                nextState.makeMove(move.from_r, move.from_c, move.to_r, move.to_c, currentPlayer);
                int eval = nextState.minimax(depth - 1, false, alpha, beta, 3 - currentPlayer);
                maxEval = max(maxEval, eval);
                alpha = max(alpha, eval);
                if (beta <= alpha) break;
            }
            return maxEval;
        }
        else {
            int minEval = numeric_limits<int>::max();
            for (const auto& move : moves) {
                InfectionGame nextState = *this;
                nextState.makeMove(move.from_r, move.from_c, move.to_r, move.to_c, currentPlayer);
                int eval = nextState.minimax(depth - 1, true, alpha, beta, 3 - currentPlayer);
                minEval = min(minEval, eval);
                beta = min(beta, eval);
                if (beta <= alpha) break;
            }
            return minEval;
        }
    }

    Move findBestMove(int player, int depth = 5) {
        auto moves = getValidMoves(player);
        if (moves.empty()) return { -1, -1, -1, -1 };

        int bestValue = numeric_limits<int>::min();
        Move bestMove = moves[0];

        for (const auto& move : moves) {
            InfectionGame nextState = *this;
            nextState.makeMove(move.from_r, move.from_c, move.to_r, move.to_c, player);

            int value = nextState.minimax(depth - 1, false,
                numeric_limits<int>::min(),
                numeric_limits<int>::max(),
                3 - player);

            if (value > bestValue) {
                bestValue = value;
                bestMove = move;
            }
        }

        return bestMove;
    }

    void processMove(const string& move, int player) {
        if (move == "u1") {
            // Отмена хода - для реализации потребуется история ходов
            cout << "UNDO not implemented yet" << endl;
            return;
        }

        // Парсинг хода в формате "a1 a2"
        stringstream ss(move);
        string from, to;
        ss >> from >> to;

        if (from.empty() || to.empty()) {
            cout << "INVALID_MOVE: bad format" << endl;
            return;
        }

        auto from_coord = parseCoordinate(from);
        auto to_coord = parseCoordinate(to);

        int from_r = from_coord.first;
        int from_c = from_coord.second;
        int to_r = to_coord.first;
        int to_c = to_coord.second;

        if (from_r == -1 || from_c == -1 || to_r == -1 || to_c == -1) {
            cout << "INVALID_MOVE: bad coordinates" << endl;
            return;
        }

        if (isValidMove(from_r, from_c, to_r, to_c, player)) {
            makeMove(from_r, from_c, to_r, to_c, player);
            cout << "VALID_MOVE: " << from << " " << to << endl;
        }
        else {
            cout << "INVALID_MOVE: not allowed" << endl;
        }
    }

    void playBotMove(int botPlayer) {
        Move move = findBestMove(botPlayer);

        if (move.from_r != -1) {
            makeMove(move.from_r, move.from_c, move.to_r, move.to_c, botPlayer);
            string from_coord = formatCoordinate(move.from_r, move.from_c);
            string to_coord = formatCoordinate(move.to_r, move.to_c);
            cout << from_coord << " " << to_coord << endl;
        }
        else {
            cout << "PASS" << endl;
        }
    }
};

int main() {
    InfectionGame game;
    string input;

    // Для совместимости с botctl - один ход на строку
    while (getline(cin, input)) {
        if (input == "quit") break;

        // Определяем, чей ход (можно адаптировать под протокол botctl)
        static int currentPlayer = 1;

        if (input == "bot") {
            game.playBotMove(currentPlayer);
            cout << "BOARD_STATE:" << endl;
            game.printBoard();
            currentPlayer = 3 - currentPlayer;
        }
        else if (!input.empty()) {
            game.processMove(input, currentPlayer);
            cout << "BOARD_STATE:" << endl;
            game.printBoard();
            currentPlayer = 3 - currentPlayer;
        }

        // Проверка конца игры
        if (game.isGameOver()) {
            int eval = game.evaluate();
            if (eval > 0) {
                cout << "GAME_OVER: Player 1 wins" << endl;
            }
            else if (eval < 0) {
                cout << "GAME_OVER: Player 2 wins" << endl;
            }
            else {
                cout << "GAME_OVER: Draw" << endl;
            }
            break;
        }

        // Сброс буфера для botctl
        cout.flush();
    }

    return 0;
}