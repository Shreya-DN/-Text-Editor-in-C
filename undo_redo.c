
#include <stdlib.h>
#include <string.h>
#include "text_editor.h"

// Create a snapshot of the complete document
char *create_snapshot(TextEditor *editor)
{
    if (editor == NULL)
    {
        return NULL;
    }

    int total = 0;
    Node *temp = editor->head;

    // Calculate memory required for all lines
    while (temp != NULL)
    {
        total += strlen(temp->data) + 1;
        temp = temp->next;
    }

    // Allocate memory for the complete snapshot
    char *snapshot = malloc(total + 1);

    if (snapshot == NULL)
    {
        return NULL;
    }

    char *ptr = snapshot;
    temp = editor->head;

    // Copy each line and add a newline character
    while (temp != NULL)
    {
        int len = strlen(temp->data);

        strcpy(ptr, temp->data);
        ptr += len;

        *ptr = '\n';
        ptr++;

        temp = temp->next;
    }

    // Mark the end of the snapshot
    *ptr = '\0';

    return snapshot;
}

// Restore the document from a saved snapshot
int restore_snapshot(TextEditor *editor, const char *snapshot, int line, int pos)
{
    if (editor == NULL || snapshot == NULL)
    {
        return 0;
    }

    // Delete all existing lines
    while (editor->head != NULL)
    {
        delete_line(editor, 1);
    }

    // Reset the cursor after clearing the document
    editor->cursor = NULL;
    editor->cursorLine = 0;
    editor->cursorPos = 0;

    // Handle an empty document
    if (snapshot[0] == '\0')
    {
        return 1;
    }

    const char *start = snapshot;
    const char *ptr = snapshot;

    // Recreate each line from the snapshot
    while (*ptr != '\0')
    {
        if (*ptr == '\n')
        {
            int len = ptr - start;

            // Allocate memory for the current line
            char *temp = malloc(len + 1);

            if (temp == NULL)
            {
                return 0;
            }

            // Copy the line and add the null terminator
            memcpy(temp, start, len);
            temp[len] = '\0';

            // Insert the recreated line into the document
            if (!insert_line(editor, temp))
            {
                free(temp);
                return 0;
            }

            free(temp);

            // Move to the beginning of the next line
            start = ptr + 1;
        }

        ptr++;
    }

    // Make sure the cursor line is valid
    if (line < 1)
    {
        line = 1;
    }

    // Move the cursor to the requested line
    editor->cursor = editor->head;
    editor->cursorLine = 1;

    while (editor->cursor->next != NULL &&editor->cursorLine < line)
    {
        editor->cursor = editor->cursor->next;
        editor->cursorLine++;
    }

    // Make sure the cursor position is within the line
    int len = strlen(editor->cursor->data);

    if (pos < 0)
    {
        pos = 0;
    }
    else if (pos > len)
    {
        pos = len;
    }

    editor->cursorPos = pos;

    return 1;
}

// Save the current document state before an edit
int save_undo_state(TextEditor *editor)
{
    if (editor == NULL)
    {
        return 0;
    }

    // Create a snapshot of the current document
    char *snapshot = create_snapshot(editor);

    if (snapshot == NULL)
    {
        return 0;
    }

    // Push the snapshot and cursor position into undo stack
    int result = push_stack(&editor->undoStack, snapshot,editor->cursorLine, editor->cursorPos);

    free(snapshot);

    if (!result)
    {
        return 0;
    }

    // Clear redo history when a new edit is performed
    while (editor->redoStack.size > 0)
    {
        Action action;

        pop_stack(&editor->redoStack, &action);
        free(action.text);
    }

    return 1;
}

// Undo the most recent editing operation
int undo(TextEditor *editor)
{
    if (editor == NULL || editor->undoStack.size == 0)
    {
        return 0;
    }

    // Save the current state in the redo stack
    char *current = create_snapshot(editor);

    if (current == NULL)
    {
        return 0;
    }

    if (!push_stack(&editor->redoStack, current,editor->cursorLine, editor->cursorPos))
    {
        free(current);
        return 0;
    }

    free(current);

    Action action;

    // Get the previous state from the undo stack
    if (!pop_stack(&editor->undoStack, &action))
    {
        return 0;
    }

    // Restore the previous document and cursor position
    int result = restore_snapshot(editor, action.text,  action.cursorLine, action.cursorPos);

    free(action.text);

    return result;
}

// Redo the previously undone operation
int redo(TextEditor *editor)
{
    if (editor == NULL || editor->redoStack.size == 0)
    {
        return 0;
    }

    // Save the current state in the undo stack
    char *current = create_snapshot(editor);

    if (current == NULL)
    {
        return 0;
    }

    if (!push_stack(&editor->undoStack, current, editor->cursorLine, editor->cursorPos))
    {
        free(current);
        return 0;
    }

    free(current);

    Action action;

    // Get the next state from the redo stack
    if (!pop_stack(&editor->redoStack, &action))
    {
        return 0;
    }

    // Restore the document and cursor position
    int result = restore_snapshot(editor, action.text,  action.cursorLine, action.cursorPos);

    free(action.text);

    return result;
}
