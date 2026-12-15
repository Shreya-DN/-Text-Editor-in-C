
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "text_editor.h"

// Initialize the text editor
void init_editor(TextEditor *editor)
{
    if (editor == NULL)
    {
        return;
    }

    // Initialize the linked list and cursor
    editor->head = NULL;
    editor->tail = NULL;
    editor->cursor = NULL;

    editor->cursorLine = 0;
    editor->cursorPos = 0;

    // Initialize clipboard
    editor->clipboard = NULL;

    // Initialize undo and redo stacks
    init_stack(&editor->undoStack);
    init_stack(&editor->redoStack);
}

// Create a new node for storing a line
Node *create_node(const char *line)
{
    if (line == NULL)
    {
        return NULL;
    }

    // Allocate memory for the new node
    Node *new = malloc(sizeof(Node));

    if (new == NULL)
    {
        return NULL;
    }

    // Allocate memory for the line text
    new->data = malloc(strlen(line) + 1);

    if (new->data == NULL)
    {
        free(new);
        return NULL;
    }

    // Copy the line into the node
    strcpy(new->data, line);

    // Initialize previous and next pointers
    new->prev = NULL;
    new->next = NULL;

    return new;
}

// Insert a new line at the end of the linked list
int insert_line(TextEditor *editor, const char *line)
{
    if (editor == NULL || line == NULL)
    {
        return 0;
    }

    Node *new = create_node(line);

    if (new == NULL)
    {
        return 0;
    }

    // If the list is empty, make the new node the first node
    if (editor->head == NULL)
    {
        editor->head = new;
        editor->tail = new;
        editor->cursor = new;

        editor->cursorLine = 1;
        editor->cursorPos = 0;
    }
    else
    {
        // Link the new node after the current last node
        new->prev = editor->tail;
        editor->tail->next = new;
        editor->tail = new;
    }

    return 1;
}

// Display all lines in the document
void display_lines(TextEditor *editor)
{
    if (editor == NULL)
    {
        return;
    }

    Node *temp = editor->head;

    while (temp != NULL)
    {
        printf("%s\n", temp->data);
        temp = temp->next;
    }
}

// Delete a line using its line number
int delete_line(TextEditor *editor, int line_no)
{
    if (editor == NULL || editor->head == NULL || line_no <= 0)
    {
        return 0;
    }

    Node *temp = editor->head;
    int count = 1;

    // Find the node at the requested line number
    while (temp != NULL && count < line_no)
    {
        temp = temp->next;
        count++;
    }

    if (temp == NULL)
    {
        return 0;
    }

    // Delete the first node
    if (temp->prev == NULL)
    {
        editor->head = temp->next;

        if (editor->head != NULL)
        {
            editor->head->prev = NULL;
        }
        else
        {
            editor->tail = NULL;
        }
    }
    // Delete the last node
    else if (temp->next == NULL)
    {
        editor->tail = temp->prev;
        editor->tail->next = NULL;
    }
    // Delete a node between two nodes
    else
    {
        temp->prev->next = temp->next;
        temp->next->prev = temp->prev;
    }

    // Update cursor if the deleted node was selected
    if (editor->cursor == temp)
    {
        editor->cursor = editor->head;
        editor->cursorLine = (editor->head != NULL) ? 1 : 0;
        editor->cursorPos = 0;
    }
    // Adjust cursor line if a line before it was deleted
    else if (editor->cursor != NULL && editor->cursorLine > line_no)
    {
        editor->cursorLine--;
    }

    // Free the deleted node's memory
    free(temp->data);
    free(temp);

    return 1;
}

// Move the cursor to the previous line
void move_cursor_up(TextEditor *editor)
{
    if (editor != NULL && editor->cursor != NULL &&
        editor->cursor->prev != NULL)
    {
        editor->cursor = editor->cursor->prev;
        editor->cursorLine--;

        // Reset cursor position in the new line
        editor->cursorPos = 0;
    }
}

// Move the cursor to the next line
void move_cursor_down(TextEditor *editor)
{
    if (editor != NULL && editor->cursor != NULL &&
        editor->cursor->next != NULL)
    {
        editor->cursor = editor->cursor->next;
        editor->cursorLine++;

        // Reset cursor position in the new line
        editor->cursorPos = 0;
    }
}

// Move the cursor one position to the left
void move_cursor_left(TextEditor *editor)
{
    if (editor != NULL && editor->cursor != NULL &&
        editor->cursorPos > 0)
    {
        editor->cursorPos--;
    }
}

// Move the cursor one position to the right
void move_cursor_right(TextEditor *editor)
{
    if (editor != NULL && editor->cursor != NULL &&
        editor->cursorPos < (int)strlen(editor->cursor->data))
    {
        editor->cursorPos++;
    }
}

// Display the current cursor information
void display_cursor(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        printf("Cursor is not positioned on any line.\n");
        return;
    }

    printf("\nCurrent Cursor:\n");
    printf("Line: %d\n", editor->cursorLine);
    printf("Position: %d\n", editor->cursorPos);
    printf("Text: %s\n", editor->cursor->data);
}

// Insert a character at the current cursor position
int insert_character(TextEditor *editor, char ch)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    int len = strlen(editor->cursor->data);

    // Validate the cursor position
    if (editor->cursorPos < 0 || editor->cursorPos > len)
    {
        return 0;
    }

    // Save the current state before editing
    if (!save_undo_state(editor))
    {
        return 0;
    }

    // Increase memory to accommodate the new character
    char *temp = realloc(editor->cursor->data, len + 2);

    if (temp == NULL)
    {
        return 0;
    }

    editor->cursor->data = temp;

    // Shift characters to the right to create space
    for (int i = len; i >= editor->cursorPos; i--)
    {
        editor->cursor->data[i + 1] = editor->cursor->data[i];
    }

    // Insert the character at the cursor position
    editor->cursor->data[editor->cursorPos] = ch;
    editor->cursorPos++;

    return 1;
}

// Delete a character at the current cursor position
int delete_character(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    int len = strlen(editor->cursor->data);

    // Check whether a character is available to delete
    if (editor->cursorPos < 0 || editor->cursorPos >= len)
    {
        return 0;
    }

    // Save the current state before editing
    if (!save_undo_state(editor))
    {
        return 0;
    }

    // Shift remaining characters to the left
    for (int i = editor->cursorPos; i < len; i++)
    {
        editor->cursor->data[i] = editor->cursor->data[i + 1];
    }

    // Reduce memory used by the line
    char *temp = realloc(editor->cursor->data, len);

    if (temp != NULL)
    {
        editor->cursor->data = temp;
    }

    return 1;
}

// Delete the character before the cursor
int backspace_character(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    // If the cursor is at the beginning of the first line, nothing to delete
    if (editor->cursorPos == 0 && editor->cursor->prev == NULL)
    {
        return 0;
    }

    // Save the current state before editing
    if (!save_undo_state(editor))
    {
        return 0;
    }

    // Case 1: Merge the current line with the previous line
    if (editor->cursorPos == 0)
    {
        Node *prev = editor->cursor->prev;

        int prevLen = strlen(prev->data);
        int currLen = strlen(editor->cursor->data);

        // Increase the previous line's memory to hold both lines
        char *temp = realloc(prev->data, prevLen + currLen + 1);

        if (temp == NULL)
        {
            return 0;
        }

        prev->data = temp;

        // Append the current line to the previous line
        strcat(prev->data, editor->cursor->data);

        Node *delete = editor->cursor;

        // Remove the current node from the linked list
        prev->next = delete->next;

        if (delete->next != NULL)
        {
            delete->next->prev = prev;
        }
        else
        {
            editor->tail = prev;
        }

        // Move the cursor to the end of the previous line
        editor->cursor = prev;
        editor->cursorPos = prevLen;
        editor->cursorLine--;

        // Free the removed node
        free(delete->data);
        free(delete);

        return 1;
    }

    // Case 2: Delete the character immediately before the cursor
    int len = strlen(editor->cursor->data);

    for (int i = editor->cursorPos - 1; i < len; i++)
    {
        editor->cursor->data[i] = editor->cursor->data[i + 1];
    }

    // Reduce memory used by the line
    char *temp = realloc(editor->cursor->data, len);

    if (temp != NULL)
    {
        editor->cursor->data = temp;
    }

    editor->cursorPos--;

    return 1;
}

// Insert a new line at the cursor position
int insert_new_line(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    Node *current = editor->cursor;
    int len = strlen(current->data);

    // Validate the cursor position
    if (editor->cursorPos < 0 || editor->cursorPos > len)
    {
        return 0;
    }

    // Create a node containing the text after the cursor
    Node *new = create_node(current->data + editor->cursorPos);

    if (new == NULL)
    {
        return 0;
    }

    // Save the current state before modifying the document
    if (!save_undo_state(editor))
    {
        free(new->data);
        free(new);
        return 0;
    }

    // Split the current line at the cursor position
    current->data[editor->cursorPos] = '\0';

    Node *next = current->next;

    // Link the new node after the current node
    new->prev = current;
    new->next = next;
    current->next = new;

    // Update the next node's previous pointer
    if (next != NULL)
    {
        next->prev = new;
    }
    else
    {
        editor->tail = new;
    }

    // Move the cursor to the new line
    editor->cursor = new;
    editor->cursorLine++;
    editor->cursorPos = 0;

    return 1;
}

// Open a file and load its contents into the editor
int open_file(TextEditor *editor, const char *filename)
{
    if (editor == NULL || filename == NULL)
    {
        return 0;
    }

    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf("Unable to open file\n");
        return 0;
    }

    // Clear the current document
    while (editor->head != NULL)
    {
        delete_line(editor, 1);
    }

    char buffer[1024];

    // Read the file line by line
    while (fgets(buffer, sizeof(buffer), fp) != NULL)
    {
        // Remove the newline character
        buffer[strcspn(buffer, "\n")] = '\0';

        if (!insert_line(editor, buffer))
        {
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);

    return 1;
}

// Save the current document into a file
int save_file(TextEditor *editor, const char *filename)
{
    if (editor == NULL || filename == NULL)
    {
        return 0;
    }

    FILE *fp = fopen(filename, "w");

    if (fp == NULL)
    {
        printf("Unable to save file\n");
        return 0;
    }

    Node *temp = editor->head;

    // Write every line into the file
    while (temp != NULL)
    {
        fprintf(fp, "%s\n", temp->data);
        temp = temp->next;
    }

    fclose(fp);

    return 1;
}

// Search for a word in the document
int search_text(TextEditor *editor, const char *word)
{
    if (editor == NULL || word == NULL || word[0] == '\0')
    {
        return 0;
    }

    Node *temp = editor->head;
    int line = 1;
    int found = 0;

    // Check every line for the requested word
    while (temp != NULL)
    {
        if (strstr(temp->data, word) != NULL)
        {
            printf("Found at line %d: %s\n", line, temp->data);
            found = 1;
        }

        temp = temp->next;
        line++;
    }

    if (!found)
    {
        printf("Text not found\n");
    }

    return found;
}

// Replace all occurrences of a word in the document
int replace_text(TextEditor *editor, const char *old_word, const char *new_word)
{
    if (editor == NULL || old_word == NULL ||
        new_word == NULL || old_word[0] == '\0')
    {
        return 0;
    }

    Node *temp = editor->head;
    int found = 0;

    // Check whether the old word exists
    while (temp != NULL)
    {
        if (strstr(temp->data, old_word) != NULL)
        {
            found = 1;
            break;
        }

        temp = temp->next;
    }

    if (!found)
    {
        return 0;
    }

    int count = 0;

    // Count all occurrences before performing replacement
    for (temp = editor->head; temp != NULL; temp = temp->next)
    {
        char *start = temp->data;
        char *pos;

        while ((pos = strstr(start, old_word)) != NULL)
        {
            count++;
            start = pos + strlen(old_word);
        }
    }

    // Save the current state before replacing text
    if (!save_undo_state(editor))
    {
        return 0;
    }

    temp = editor->head;

    // Process each line in the document
    while (temp != NULL)
    {
        char *start = temp->data;
        char *pos;
        int size = 0;
        int capacity = strlen(temp->data) + 1;

        // Allocate memory for the updated line
        char *result = malloc(capacity);

        if (result == NULL)
        {
            return 0;
        }

        result[0] = '\0';

        // Copy unchanged text and insert the replacement word
        while ((pos = strstr(start, old_word)) != NULL)
        {
            int len = pos - start;
            int needed = size + len + strlen(new_word) + 1;

            // Increase memory if the replacement needs more space
            if (needed > capacity)
            {
                capacity = needed * 2;

                char *new_result = realloc(result, capacity);

                if (new_result == NULL)
                {
                    free(result);
                    return 0;
                }

                result = new_result;
            }

            // Copy the text before the matched word
            memcpy(result + size, start, len);
            size += len;

            // Insert the replacement word
            strcpy(result + size, new_word);
            size += strlen(new_word);

            // Continue searching after the matched word
            start = pos + strlen(old_word);
        }

        // Copy the remaining text after the last match
        int remaining = strlen(start);

        if (size + remaining + 1 > capacity)
        {
            char *new_result = realloc(result, size + remaining + 1);

            if (new_result == NULL)
            {
                free(result);
                return 0;
            }

            result = new_result;
        }

        strcpy(result + size, start);

        // Replace the old line with the updated line
        free(temp->data);
        temp->data = result;

        temp = temp->next;
    }

    return count;
}

// Copy the current line into the clipboard
int copy_line(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    // Allocate memory for the copied line
    char *temp = malloc(strlen(editor->cursor->data) + 1);

    if (temp == NULL)
    {
        return 0;
    }

    // Copy the current line
    strcpy(temp, editor->cursor->data);

    // Replace the previous clipboard contents
    free(editor->clipboard);
    editor->clipboard = temp;

    return 1;
}

// Cut the current line and store it in the clipboard
int cut_line(TextEditor *editor)
{
    if (editor == NULL || editor->cursor == NULL)
    {
        return 0;
    }

    int line = editor->cursorLine;

    // Copy the line before deleting it
    if (!copy_line(editor))
    {
        return 0;
    }

    // Save the current state before deleting the line
    if (!save_undo_state(editor))
    {
        return 0;
    }

    return delete_line(editor, line);
}

// Paste the clipboard contents after the current line
int paste_line(TextEditor *editor)
{
    if (editor == NULL || editor->clipboard == NULL)
    {
        return 0;
    }

    // Create a new node using clipboard contents
    Node *new = create_node(editor->clipboard);

    if (new == NULL)
    {
        return 0;
    }

    // Save the current state before inserting the line
    if (!save_undo_state(editor))
    {
        free(new->data);
        free(new);
        return 0;
    }

    // If the document is empty, make this the first line
    if (editor->cursor == NULL)
    {
        editor->head = new;
        editor->tail = new;
        editor->cursor = new;

        editor->cursorLine = 1;
        editor->cursorPos = 0;

        return 1;
    }

    Node *current = editor->cursor;
    Node *next = current->next;

    // Insert the new node after the current node
    new->prev = current;
    new->next = next;
    current->next = new;

    // Update the next node's previous pointer
    if (next != NULL)
    {
        next->prev = new;
    }
    else
    {
        editor->tail = new;
    }

    // Move the cursor to the pasted line
    editor->cursor = new;
    editor->cursorLine++;
    editor->cursorPos = 0;

    return 1;
}
