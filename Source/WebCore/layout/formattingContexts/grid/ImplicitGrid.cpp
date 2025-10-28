/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"
#include "ImplicitGrid.h"

#include "GridAreaLines.h"
#include "GridLayout.h"
#include "PlacedGridItem.h"
#include "UnplacedGridItem.h"
#include <wtf/Range.h>

namespace WebCore {
namespace Layout {

// The implicit grid is created from the explicit grid + items that are placed outside
// of the explicit grid. Since we know the explicit tracks from style we start the
// implicit grid as exactly the explicit grid and allow placement to add implicit
// tracks and grow the grid.
ImplicitGrid::ImplicitGrid(int gridTemplateColumnsCount, int gridTemplateRowsCount, const UnplacedGridItems& unplacedGridItems)
{
    // Calculate the implicit grid bounds by examining all items with explicit positions.
    // Grid positions can be negative (creating implicit tracks before line 1), so we use signed ints.
    int implicitRowsBeforeExplicitGrid = 0;
    int implicitColumnsBeforeExplicitGrid = 0;
    // Maximum indices start at the explicit grid size.
    int maximumRowIndex = gridTemplateRowsCount;
    int maximumColumnIndex = gridTemplateColumnsCount;

    auto processItem = [&](const UnplacedGridItem& item) {
        if (item.hasDefiniteRowPosition()) {
            auto [rowStart, rowEnd] = item.definiteRowStartEnd();
            if (rowStart < 0)
                implicitRowsBeforeExplicitGrid = std::max<int>(implicitRowsBeforeExplicitGrid, -rowStart);
            if (rowEnd < 0)
                implicitRowsBeforeExplicitGrid = std::max<int>(implicitRowsBeforeExplicitGrid, -rowEnd);
            maximumRowIndex = std::max(maximumRowIndex, rowEnd);
        }

        if (item.hasDefiniteColumnPosition()) {
            auto [columnStart, columnEnd] = item.definiteColumnStartEnd();
            if (columnStart < 0)
                implicitColumnsBeforeExplicitGrid = std::max<int>(implicitColumnsBeforeExplicitGrid, -columnStart);
            if (columnEnd < 0)
                implicitColumnsBeforeExplicitGrid = std::max<int>(implicitColumnsBeforeExplicitGrid, -columnEnd);
            maximumColumnIndex = std::max(maximumColumnIndex, columnEnd);
        }
    };

    for (const auto& item : unplacedGridItems.nonAutoPositionedItems)
        processItem(item);
    for (const auto& item : unplacedGridItems.definiteRowPositionedItems)
        processItem(item);

    m_explicitGridRowStart = implicitRowsBeforeExplicitGrid;
    m_explicitGridColumnStart = implicitColumnsBeforeExplicitGrid;

    m_gridMatrix = Vector(maximumRowIndex + implicitRowsBeforeExplicitGrid, Vector<GridCell>(maximumColumnIndex + implicitColumnsBeforeExplicitGrid));
}

void ImplicitGrid::insertUnplacedGridItem(const UnplacedGridItem& unplacedGridItem)
{
    // https://drafts.csswg.org/css-grid/#common-uses-numeric
    auto explicitColumnStart = unplacedGridItem.explicitColumnStart();
    auto explicitColumnEnd = unplacedGridItem.explicitColumnEnd();
    auto explicitRowStart = unplacedGridItem.explicitRowStart();
    auto explicitRowEnd = unplacedGridItem.explicitRowEnd();

    // Translate to grid matrix indices by adding the offset for implicit tracks in the negative direction.
    auto columnStart = translateColumnToMatrixIndex(explicitColumnStart);
    auto columnEnd = translateColumnToMatrixIndex(explicitColumnEnd);
    auto rowStart = translateRowToMatrixIndex(explicitRowStart);
    auto rowEnd = translateRowToMatrixIndex(explicitRowEnd);

    // After translation, indices should be within the implicit grid bounds [0, size).
    auto columnsCount = static_cast<int>(this->columnsCount());
    auto rowsCount = static_cast<int>(this->rowsCount());
    if (columnStart < 0 || columnEnd < 0 || rowStart < 0 || rowEnd < 0 || columnEnd > columnsCount || rowEnd > rowsCount) {
        ASSERT_NOT_REACHED();
        return;
    }

    // Grid items with inverted ranges (end <= start) are not yet supported.
    if (columnEnd <= columnStart || rowEnd <= rowStart) {
        ASSERT_NOT_IMPLEMENTED_YET();
        return;
    }

    // Multi-cell items (spanning multiple columns) are not yet supported.
    if (columnEnd - columnStart > 1) {
        ASSERT_NOT_IMPLEMENTED_YET();
        return;
    }

    // Multi-cell items (spanning multiple rows) are not yet supported.
    if (rowEnd - rowStart > 1) {
        ASSERT_NOT_IMPLEMENTED_YET();
        return;
    }

    auto columnsRange = WTF::Range(columnStart, columnEnd);
    auto rowsRange = WTF::Range(rowStart, rowEnd);
    for (auto rowIndex = rowsRange.begin(); rowIndex < rowsRange.end(); ++rowIndex) {
        for (auto columnIndex = columnsRange.begin(); columnIndex < columnsRange.end(); ++columnIndex)
            m_gridMatrix[rowIndex][columnIndex].append(unplacedGridItem);
    }

}

GridAreas ImplicitGrid::gridAreas() const
{
    GridAreas gridAreas;
    gridAreas.reserveInitialCapacity(rowsCount() * columnsCount());

    for (size_t rowIndex = 0; rowIndex < m_gridMatrix.size(); ++rowIndex) {
        for (size_t columnIndex = 0; columnIndex < m_gridMatrix[rowIndex].size(); ++columnIndex) {

            const auto& gridCell = m_gridMatrix[rowIndex][columnIndex];
            for (const auto& unplacedGridItem : gridCell) {
                gridAreas.ensure(unplacedGridItem, [&]() {
                    return GridAreaLines { columnIndex, columnIndex + 1, rowIndex, rowIndex + 1 };
                });
            }
        }
    }
    return gridAreas;
}

void ImplicitGrid::insertDefiniteRowItem(const UnplacedGridItem& unplacedGridItem, GridAutoFlowOptions autoFlowOptions, HashMap<unsigned, unsigned, DefaultHash<unsigned>, WTF::UnsignedWithZeroKeyHashTraits<unsigned>>* rowCursors)
{
    // Step 2 of CSS Grid auto-placement algorithm:
    // Process items locked to a given row (definite row position, auto column position)
    // See: https://www.w3.org/TR/css-grid-1/#auto-placement-algo

    auto columnSpan = unplacedGridItem.columnSpanSize();
    // FIXME: Support multi-column spans
    ASSERT(columnSpan == 1);

    ASSERT(unplacedGridItem.hasDefiniteRowPosition() && !unplacedGridItem.hasDefiniteColumnPosition());
    auto [rowStart, rowEnd] = unplacedGridItem.definiteRowStartEnd();
    // FIXME: Support multi-row spans
    ASSERT(rowEnd - rowStart == 1);

    // Translate from explicit grid coordinates to grid matrix indices.
    auto translatedRowStart = translateRowToMatrixIndex(rowStart);
    auto translatedRowEnd = translateRowToMatrixIndex(rowEnd);

    // After translation, indices should be within the implicit grid bounds [0, size).
    if (translatedRowStart < 0 || translatedRowEnd < 0 || translatedRowEnd > int(rowsCount())) {
        ASSERT_NOT_REACHED();
        return;
    }

    ASSERT(translatedRowEnd > translatedRowStart);

    std::optional<size_t> columnPosition;
    if (autoFlowOptions.strategy == PackingStrategy::Dense) {
        // Dense packing: always start searching from column 0
        columnPosition = findFirstAvailableColumnPosition(translatedRowStart, translatedRowEnd, columnSpan, 0);
    } else {
        size_t startSearchColumn = 0;
        for (int row = translatedRowStart; row < translatedRowEnd; ++row)
            startSearchColumn = std::max(startSearchColumn, static_cast<size_t>(rowCursors->get(row)));
        columnPosition = findFirstAvailableColumnPosition(translatedRowStart, translatedRowEnd, columnSpan, startSearchColumn);
    }

    if (!columnPosition) {
        ASSERT_NOT_IMPLEMENTED_YET();
        // FIXME: Handle implicit grid growth when no space is found within current grid
        return;
    }

    insertItemInArea(unplacedGridItem, *columnPosition, *columnPosition + columnSpan, translatedRowStart, translatedRowEnd);

    if (autoFlowOptions.strategy != PackingStrategy::Dense) {
        for (int row = translatedRowStart; row < translatedRowEnd; ++row)
            rowCursors->set(row, static_cast<unsigned>(*columnPosition + columnSpan));
    }
}

std::optional<size_t> ImplicitGrid::findFirstAvailableColumnPosition(int rowStart, int rowEnd, size_t columnSpan, size_t startSearchColumn) const
{
    auto currentColumnsCount = columnsCount();

    // Validate we can fit the span within the grid
    if (columnSpan > currentColumnsCount)
        ASSERT_NOT_IMPLEMENTED_YET();

    // Search within existing grid bounds
    for (size_t columnStart = startSearchColumn; columnStart <= currentColumnsCount - columnSpan; ++columnStart) {
        if (isCellRangeEmpty(columnStart, columnStart + columnSpan, rowStart, rowEnd))
            return columnStart;
    }
    // FIXME: Support implicit grid growth
    return std::nullopt;
}

bool ImplicitGrid::isCellRangeEmpty(size_t columnStart, size_t columnEnd, int rowStart, int rowEnd) const
{
    for (int row = rowStart; row < rowEnd; ++row) {
        for (size_t column = columnStart; column < columnEnd; ++column) {
            if (!m_gridMatrix[row][column].isEmpty())
                return false;
        }
    }
    return true;
}

void ImplicitGrid::insertItemInArea(const UnplacedGridItem& unplacedGridItem, size_t columnStart, size_t columnEnd, int rowStart, int rowEnd)
{
    for (int row = rowStart; row < rowEnd; ++row) {
        for (size_t column = columnStart; column < columnEnd; ++column)
            m_gridMatrix[row][column].append(unplacedGridItem);
    }
}

} // namespace Layout
} // namespace WebCore
