// Copyright (c) 2026 Bill Silver of Nobleboro, Maine. I grant you a
// non-exclusive license to do as you please with the following source code at
// your own risk, as long as you include this copyright notice in copies or
// derived works made from porions or the entirety of the code.

// **************************************
// *                                    *
// *  Solve Edison's Calibron12 Puzzle  *
// *                                    *
// **************************************

#include <iostream>
#include <format>
#include <bit>
#include <vector>
#include <array>
#include <utility>
#include <chrono>

// ***********
// *         *
// *  Timer  *
// *         *
// ***********

// A simple timer class using the portable high res clock in chrono.
class Timer
{
public:
  using Clock = std::chrono::high_resolution_clock;

  Timer()
  {
    t0_ = Clock::now();
  }

  double elapsedSeconds() const
  {
    Clock::duration t = Clock::now() - t0_;
    return (double)t.count() * clockPeriod;
  }

private:
  static constexpr double clockPeriod =
    (double)Clock::duration::period::num / Clock::duration::period::den;
  Clock::time_point t0_;
};

// ***************
// *             *
// *  Utilities  *
// *             *
// ***************

const std::locale Locale{"en_US.utf8"};

// Bit sets for four sides, corners. One bit for each piece
using Four = std::array<uint32_t, 4>;

// Return with bit n set
inline constexpr uint32_t bit(int n) { return 1 << n; }

// Get bit number of least significant 1, wrapper for hardware intrinsic.
// Undefined if n = 0
inline constexpr int bitNum(uint32_t n) { return std::countr_zero(n); }

// Get bit number of least significant 1, and clear that 1. Undefined if x == 0.
inline int lowOne(uint32_t& x)
{
  int n = bitNum(x);
  x ^= bit(n);
  return n;
}

// Used for 0 <= n <= 4. 
constexpr int factorial(int n)
{
  int f = 1;
  for (int i = 2; i <= n; ++i)
    f *= i;
  return f;
}

// ****************
// *              *
// *  The Pieces  *
// *              *
// ****************
//
// Edison's original instructions said to assemble the pieces into a rectangle,
// with dimensions unspecified. His pieces did not state their dimensions. We use
// the dimensions given in the Creative Crafthouse puzzle, and their hint that the
// solution is a square assembly. The total area of the 12 pieces is 2^6 * 7^2 units,
// so there are only 10 distinct rectangles that can be made, and most can be
// ruled out by inspection.
//
// int is used for piece number, 0 - 11. uint32_t is used for a bit set of one
// or more pieces

constexpr int PieceCount = 12;
constexpr int SideLength = 56;

int Pieces[PieceCount][2] =
{
  {14, 4}, {10, 7}, {28, 6}, {28, 7}, {17, 14}, {21, 14},
  {21, 14}, {21, 18}, {21, 18}, {28, 14}, {32, 10}, {32, 11}
};

// Equivalent pieces
constexpr uint32_t eq0a = 1 << 5;
constexpr uint32_t eq0b = 1 << 6;
constexpr uint32_t eq1a = 1 << 7;
constexpr uint32_t eq1b = 1 << 8;

// *********************************
// *                               *
// *  Find Potential Border Sides  *
// *                               *
// *********************************

// A potential border side is a set of pieces and associated orientations whose
// combined length is SideLength. Sets are unordered of course.

class SideDescriptor
{
public:
  SideDescriptor(int pieces, int orients)
    : pieces_(pieces), orients_(orients)
  { }

  int size() const { return std::popcount(pieces_); }

  uint32_t pieces() const { return pieces_;}
  uint32_t orients() const { return orients_; }

private:
  uint32_t pieces_;
  uint32_t orients_;
};

std::vector<SideDescriptor> getPotentialSides()
{
  Timer t;
  std::vector<SideDescriptor> sideList;

  // Each piece can be not used or used in each of two orientations, 3^12 combinations
  for (int select = 1; select < 531441; ++select)
  {
    int sideLen = 0;
    uint32_t pieces = 0, orients = 0;

    for (int k = select, piece = 0; k > 0; k /= 3, ++piece)
    {
      int orientation = k % 3 - 1;
      if (orientation >= 0)
      {
        sideLen += Pieces[piece][orientation];
        if (sideLen > SideLength)
          break;
        pieces |= 1 << piece;
        orients |= orientation << piece;
      }
    }

    if (sideLen == SideLength)
      sideList.emplace_back(pieces, orients);
  }

  double time = t.elapsedSeconds();
  std::cout << std::format("{} side sets in {:.3f} seconds\n", sideList.size(), time);

  return sideList;
}

// ***********
// *         *
// *  Poses  *
// *         *
// ***********
//
// A pose is a piece at a specific position in the 56x56 grid. It includes
// two Spans that define its position and extent in x and y.

// A Span covers the range [start() .. end() ). 
class Span
{
public:
  Span() = default;

  Span(int start, int len)
    : start_(start), len_(len)
  {
    if (len < 0)
    {
      start_ += len;
      len_ = -len_;
    }
  }

  int start() const { return start_;}
  int len() const { return len_;}
  int end() const { return start_ + len_;}

  // Return true if the other span overlaps this one
  bool overlap(const Span& other) const
  {
    return !(start() >= other.end() || end() <= other.start());
  }

private:
  int start_;
  int len_;
};

class Pose
{
public:
  Pose() = default;

  // Construct on one of the four sides. offset is position along the side
  Pose(int piece, int orientation, int side, int offset)
  {
    piece_ = piece;
    switch (side)
    {
    case 0:
      span_[0] = Span(offset, Pieces[piece][orientation]);
      span_[1] = Span(0, Pieces[piece][orientation ^ 1]);
      break;

    case 1:
      span_[0] = Span(0, Pieces[piece][orientation ^ 1]);
      span_[1] = Span(SideLength - offset, -Pieces[piece][orientation]);
      break;

    case 2:
      span_[0] = Span(SideLength - offset, -Pieces[piece][orientation]);
      span_[1] = Span(SideLength, -Pieces[piece][orientation ^ 1]);
      break;

    case 3:
      span_[0] = Span(SideLength, -Pieces[piece][orientation ^ 1]);
      span_[1] = Span(offset, Pieces[piece][orientation]);
      break;
    }
  }

  // Place the piece at the given position
  void place(int piece, int orientation, int x0, int y0)
  {
    piece_ = piece;
    span_[0] = Span(x0, Pieces[piece][orientation]);
    span_[1] = Span(y0, Pieces[piece][orientation ^ 1]);
  }

  const Span& span(int i) const { return span_[i]; }

  // Shortcuts
  int xlo() const { return span_[0].start(); }
  int xhi() const { return span_[0].end  (); }
  int ylo() const { return span_[1].start(); }
  int yhi() const { return span_[1].end  (); }

  // This pose fits with other if they don't overlap
  bool fits(const Pose& other) const
  {
    for (int i = 0; i < 2; ++i)
      if (!span_[i].overlap(other.span_[i]))
        return true;
    return false;
  }

  int pieceNum() const { return piece_;}

  std::string name() const
  {
    return std::format("{}x{}", Pieces[piece_][0], Pieces[piece_][1]);
  }

private:
  int piece_;
  Span span_[2];
};

// ***********************************************
// *                                             *
// *  Split Border into Corners and Middle Sets  *
// *                                             *
// ***********************************************
//
// A border is defined by four specific corners and four sets of pieces
// for each side. The pieces contain the corners due to the way they
// are generated. splitBorder produces just the middle sets (i.e.
// pieces without the corners), which will contain 0 - 4 pieces.

void splitBorder(const Four& pieces, const Four& corners, Four& middleSets)
{
  uint32_t allCorners = corners[0];
  for (int i = 1; i < 4; ++i)
    allCorners |= corners[i];

  for (int i = 0; i < 4; ++i)
    middleSets[i] = pieces[i] & ~allCorners;
}

// **************************
// *                        *
// *  Equal Piece Symmetry  *
// *                        *
// **************************

// Two 21x14 and two 21x18 pieces. 

bool epsym(const Four& corners, const Four& middleSets, uint32_t p0, uint32_t p1)
{
  uint32_t both = p0 | p1;
  for (int i = 0; i < 4; ++i)
  {
    if ((corners[i] & p0) != 0)
      return true;
    if ((corners[i] & p1) != 0)
      return false;
    if ((middleSets[i] & both) == p0)
      return true;
    if ((middleSets[i] & both) == p1)
      return false;
  }

  return true;
}

bool equalPieceSymmetry(const Four& pieces, const Four& corners)
{
  Four middleSets;
  splitBorder(pieces, corners, middleSets);
  return epsym(corners, middleSets, eq0a, eq0b) && epsym(corners, middleSets, eq1a, eq1b);
}

// ************************
// *                      *
// *  Find Valid Borders  *
// *                      *
// ************************

// This table is used to expand middle piece sets into a sequence of ordered
// vectors comprising all permutations of the pieces in the set. The first n!
// sub-arrays and and the first n elements of each sub-array of the table are
// used for a middle set of size n.
int permutationTable[24][4] =
{
  { 0, 1, 2, 3},
  { 1, 0, 2, 3},
  { 0, 2, 1, 3},
  { 1, 2, 0, 3},
  { 2, 0, 1, 3},
  { 2, 1, 0, 3},

  { 0, 1, 3, 2},
  { 1, 0, 3, 2},
  { 0, 2, 3, 1},
  { 1, 2, 3, 0},
  { 2, 0, 3, 1},
  { 2, 1, 3, 0},

  { 0, 3, 1, 2},
  { 1, 3, 0, 2},
  { 0, 3, 2, 1},
  { 1, 3, 2, 0},
  { 2, 3, 0, 1},
  { 2, 3, 1, 0},

  { 3, 0, 1, 2},
  { 3, 1, 0, 2},
  { 3, 0, 2, 1},
  { 3, 1, 2, 0},
  { 3, 2, 0, 1},
  { 3, 2, 1, 0}
};

// Expand middleSet into middleVec in some order, doesn't matter which one
int getMiddles(uint32_t middleSet, int* middleVec)
{
  int middleNum = 0;
  while (middleSet != 0)
    middleVec[middleNum++] = lowOne(middleSet);
  return middleNum;
}

bool tryPlace(std::vector<Pose>& border, int look)
{
  for (int k = 0; k < look; ++k)
    if (!border.back().fits(border[k]))
      return false;
  return true;
}

// Place num middles along side of a border using the permutation specified by combo
// and starting at specified offset along the side, i.e. just after the corner piece.
// 0 <= side < 4. 0 <= combo < num!. Poses of the placed pieces are pushed onto
// border. Return true if none of the placed pieces overlap previously placed
// pieces. If false is returned, an undefined number of pieces have been pushed.
bool placeMiddles(const int* middles, int num, int combo, const Four& orients, int side,
                  int offset, std::vector<Pose>& border)
{
  int prevSides = (int)border.size() - 1;

  for (int mp = 0; mp < num; ++mp)
  {
    int piece = middles[permutationTable[combo][mp]];
    int orient = (orients[side] >> piece) & 1;
    const Pose& pose = border.emplace_back(piece, orient, side, offset);

    if (!tryPlace(border, prevSides))
      return false;

    offset += pose.span(side & 1).len();
  }

  return true;
}

// Recursive exhaustive search for valid borders, where none of the pieces overlap.
// Valid borders are added to borderList.
void borderSearch(const Four& corners, const Four& middleSets, const Four& orients, int side,
                  std::vector<Pose>& border, std::vector<std::vector<Pose>>& borderList)
{
  int piece = bitNum(corners[side]);
  int orient = (orients[side] >> piece) & 1;
  const Pose& pose = border.emplace_back(piece, orient, side, 0);
  size_t size = border.size();

  if (!tryPlace(border, size - 1))
    return;

  int middles[4];
  int middleNum = getMiddles(middleSets[side], middles);
  int middleCombos = factorial(middleNum);

  for (int combo = 0; combo < middleCombos; ++combo)
  {
    border.resize(size);
    int offset = border.back().span(side & 1).len();
    if (placeMiddles(middles, middleNum, combo, orients, side, offset, border))
    {
      if (side < 3)
        borderSearch(corners, middleSets, orients, side + 1, border, borderList);
      else
        borderList.push_back(border);
    }
  }
}

// Generate all potential borders and find the valid ones, which are added to borderList.
// This is nested loops rather than a cleaner recursive method because each level is
// a little different. All side combinations are considered, with rotation, reflection,
// and equal piece symmetries considered only once. 
void findValidBorders(std::vector<SideDescriptor> sideList,
                      std::vector<std::vector<Pose>>& borderList)
{
  std::cout << "\nFinding borders\n";

  Timer t;

  uint64_t borderSets = 0;
  uint64_t potentialBorders = 0;
  uint32_t loopCounter = 0;

  Four pieces, orients, corners;

  std::vector<Pose> border;


  for (const SideDescriptor& sd0 : sideList)
  {
    pieces[0] = sd0.pieces();
    orients[0] = sd0.orients();

    uint32_t pbits0 = pieces[0];
    while (pbits0 != 0)
    {
      corners[0] = bit(lowOne(pbits0));
      for (const SideDescriptor& sd1 : sideList)
      {
        pieces[1] = sd1.pieces();
        orients[1] = sd1.orients();
        if ((pieces[0] & pieces[1]) != corners[0] || (corners[0] & (orients[0] ^ orients[1])) == 0)
          continue;

        uint32_t pieces01 = pieces[0] | pieces[1];
        uint32_t pbits1 = pieces[1] ^ corners[0];
        while (pbits1 != 0)
        {
          corners[1] = bit(lowOne(pbits1));
          if (corners[1] < corners[0])
            continue;

          for (const SideDescriptor& sd2 : sideList)
          {
            pieces[2] = sd2.pieces();
            orients[2] = sd2.orients();
            if ((pieces01 & pieces[2]) != corners[1] || (corners[1] & (orients[1] ^ orients[2])) == 0)
              continue;

            uint32_t pieces12 = pieces[1] | pieces[2];
            uint32_t pbits2 = pieces[2] ^ corners[1];
            while (pbits2 != 0)
            {
              corners[2] = bit(lowOne(pbits2));
              if (corners[2] < corners[0])
                continue;

              for (const SideDescriptor& sd3 : sideList)
              {
                pieces[3] = sd3.pieces();
                orients[3] = sd3.orients();
                if ((pieces12 & pieces[3]) != corners[2] || (corners[2] & (orients[2] ^ orients[3])) == 0)
                  continue;

                uint32_t closeCorner = (pieces[0] ^ corners[0]) & (pieces[3] ^ corners[2]);
                closeCorner &= orients[0] ^ orients[3];

                while (closeCorner != 0)
                {
                  corners[3] = bit(lowOne(closeCorner));
                  if (corners[3] < corners[0] || corners[3] < corners[1])
                    continue;

                  if ((pieces[0] & pieces[3]) != corners[3])
                    continue;

                  if (!equalPieceSymmetry(pieces, corners))
                    continue;

                  Four middleSets;
                  splitBorder(pieces, corners, middleSets);
                  border.clear();
                  borderSearch(corners, middleSets, orients, 0, border, borderList);

                  ++borderSets;
                  int combos = 1;
                  for (uint32_t set : middleSets)
                    combos *= factorial(std::popcount(set));
                  potentialBorders += combos;
                }
              }
            }
          }
        }
      }
    }
  }

  double time = t.elapsedSeconds();
  std::cout << 
    std::format(Locale, "\nStart with {:9L} potential border sets\nExpands to {:9L} potential borders\n"
                        "Reduces to {:9L} valid borders in {:.3f} seconds\n",
                borderSets, potentialBorders, borderList.size(), time);

  std::array<int, 13> borderSizeHist;
  borderSizeHist.fill(0);
  for (const auto& border : borderList)
    ++borderSizeHist[border.size()];
  std::cout << "\nBordeSize    Number\n";
  for (int i = 0; i <= 12; ++i)
    if (borderSizeHist[i] > 0)
      std::cout << std::format("   {:2}        {:6}\n", i, borderSizeHist[i]);
}

// *********************
// *                   *
// *  Grid Operations  *
// *                   *
// *********************
//
// A 56x56 grid of bools is used to help find solutions for each valid border.
// The grid marks positions not yet occupied by placed pieces, allowing a free
// corner where some piece must be placed to be found easily and quickly.
class Grid
{
public:
  Grid()
  {
    for (auto& line : grid_)
      line.fill(true);
  }

  // Add or remove a piece from te grid. Poses are assumed non-overlapping.
  void flip(const Pose& pose)
  {
    for (int y = pose.ylo(); y < pose.yhi(); ++y)
      for (int x = pose.xlo(); x < pose.xhi(); ++x)
        grid_[y][x] = !grid_[y][x];
  }

  void freeCorner(int& x, int& y)
  {
    constexpr int margin = 4;   // smallest piece dimension
    for (y = margin; y < SideLength - margin; ++y)
      for (x = margin; x < SideLength - margin; ++x)
        if (grid_[y][x])
          return;
  }

private:
  std::array<std::array<bool, SideLength>, SideLength> grid_;
};

// ********************
// *                  *
// *  Find Solutions  *
// *                  *
// ********************

// Recursive search for solutions. piecesToFit is a set of zero or mroe pieces
// not yet part of alreadyFit. A free corner is found, where at least one
// piece must go (either orientation). If no piece fits at that corner
// we're done. If a piece fits, place it and recurse to one smaller set
// and one larger assembly.
bool solutionFound(uint32_t piecesToFit, Grid& grid, std::vector<Pose>& alreadyFit)
{
  if (piecesToFit == 0)
    return true;

  int x, y;
  grid.freeCorner(x, y);

  uint32_t nextToTry = piecesToFit;

  // Loop over all pieces still to fit and both orientations. If a fit is found,
  // look for a solution with the next smaller number of pieces to fit.
  do
  {
    int piece = lowOne(nextToTry);
    for (int orient = 0; orient < 2; ++orient)
    {
      Pose pose;
      pose.place(piece, orient, x, y);
      for (const Pose& p : alreadyFit)
        if (!pose.fits(p))
          goto next;

      grid.flip(pose);
      alreadyFit.push_back(pose);

      if (solutionFound(piecesToFit ^ bit(piece), grid, alreadyFit))
        return true;

      grid.flip(pose);
      alreadyFit.pop_back();
    next:;
    }
    
  }
  while (nextToTry != 0);

  return false;
}

std::vector<std::vector<Pose>> findSolutions(const std::vector<std::vector<Pose>>& borderList)
{
  std::cout << "\nFinding solutions\n";

  std::vector<std::vector<Pose>> solutions;

  for (int b = 0; b < borderList.size(); ++b)
  {
    // make a copy of the next valid border
    std::vector<Pose> border = borderList[b];

    // find pieces not in the border
    uint32_t pieces = 0;
    for (const Pose& pose : border)
      pieces |= bit(pose.pieceNum());
    pieces ^= 0xFFF;

    // Add them to the grid
    Grid grid;
    for (const Pose& pose : border)
      grid.flip(pose);

    // Recursive search for solutions
    if (solutionFound(pieces, grid, border))
      solutions.push_back(border);
  }

  return solutions;
}

// ********************************
// *                              *
// *  Show an Assembly of Pieces  *
// *                              *
// ********************************

std::string showAssembly(const std::vector<Pose>& poses)
{
  std::array<std::array<char, SideLength * 2>, SideLength> dsply;
  for (auto& line : dsply)
    line.fill(' ');

  for (const Pose& pose : poses)
  {
    for (int x = 2 * pose.xlo() + 1; x < 2 * (pose.xhi() - 1); ++x)
    {
      dsply[pose.ylo()    ][x] = '-';
      dsply[pose.yhi() - 1][x] = '-';
    }

    for (int y = pose.ylo() + 1; y < pose.yhi() - 1; ++y)
    {
      dsply[y][2 * (pose.xlo()    )] = '|';
      dsply[y][2 * (pose.xhi() - 1)] = '|';
    }

    int y = (pose.ylo() + pose.yhi()) / 2;
    int x = (pose.xlo() + pose.xhi()) - 3;
    for (char c : pose.name())
      dsply[y][x++] = c;
  }

  std::string s;
  for (const auto& line : dsply)
  {
    for (char c : line)
      s += c;
    s += '\n';
  }

  return s;
}

// ******************
// *                *
// *  Main Program  *
// *                *
// ******************

int main(int argc, const char** argv)
{
  Timer tAll;
  std::vector<SideDescriptor> sideList = getPotentialSides();

  std::vector<std::vector<Pose>> borderList;
  findValidBorders(sideList, borderList);

  Timer t;
  std::vector<std::vector<Pose>> solutions = findSolutions(borderList);
  double time = t.elapsedSeconds(), timeAll = tAll.elapsedSeconds();

  std::cout << std::format("{} solution{} in {:.3f} seconds\nTotal time {:.3f} seconds\n",
                           solutions.size(), solutions.size() == 1 ? "" : "s", time, timeAll);

  for (const std::vector<Pose>& solution : solutions)
    std::cout << showAssembly(solution);
}