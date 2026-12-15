/*
Name: shreya D N
Admission ID: 26018_229
project : Text editor
submission date : 15/12/2026

Description:

Developed a command-line-based Text Editor using C programming. The project uses a Doubly Linked List to manage document lines and Dynamic Array Stacks to implement multiple-level Undo and Redo operations. It supports text insertion, deletion, cursor navigation, file handling, search and replace, copy, cut, and paste operations. Dynamic memory allocation is used to manage document content efficiently.

1. main.c
- main() – Initializes the editor, accepts user commands, and calls the required functions.
- insert_text() – Inserts the given text at the current cursor position.
- delete_text() – Deletes the specified number of characters.
- clear_stack() – Frees all actions stored in a stack.
- clear_history() – Clears undo and redo histories.
- close_document() – Clears document content, clipboard, and history.
- free_editor() – Frees all dynamically allocated editor memory.
2. text_editor.c
- init_editor() – Initializes the text editor.
- create_node() – Creates a new linked list node.
- insert_line() – Inserts a new line into the document.
- delete_line() – Deletes a specified line.
- display_lines() – Displays all document lines.
- move_cursor_up() – Moves the cursor to the previous line.
- move_cursor_down() – Moves the cursor to the next line.
- move_cursor_left() – Moves the cursor one position left.
- move_cursor_right() – Moves the cursor one position right.
- display_cursor() – Displays the current cursor position and line.
- insert_character() – Inserts a single character.
- delete_character() – Deletes a character at the cursor.
- insert_new_line() – Splits the current line into two lines.
- backspace_character() – Deletes the previous character or merges lines.
- open_file() – Opens and loads a text file.
- save_file() – Saves document content into a file.
- search_text() – Searches for a word in the document.
- replace_text() – Replaces occurrences of a word.
- copy_line() – Copies the current line.
- cut_line() – Copies and removes the current line.
- paste_line() – Inserts the copied line after the current line.
3. stack.c
- init_stack() – Initializes the dynamic array stack.
- push_stack() – Adds an action to the stack.
- pop_stack() – Removes and returns the top action.
4. undo_redo.c
- create_snapshot() – Creates a copy of the complete document.
- restore_snapshot() – Restores document content from a snapshot.
- save_undo_state() – Saves the current document state before modification.
- undo() – Reverts the most recent modification.
- redo() – Reapplies the previously undone modification.
5. text_editor.h
Contains the structures (Node, Action, DynamicArrayStack, TextEditor) and function declarations used across the project.
Main concepts used
- Doubly Linked List
- Dynamic Array
- Stack (LIFO)
- Dynamic Memory Allocation
- File Handling
- String Manipulation
- Pointer Handling


Expected output
========== TEXT EDITOR ==========

Available Commands:
insert <text>
delete <num_chars>
enter
left
right
up
down
open <filename>
save <filename>
close
find <word>
replace <old_word> <new_word>
copy
cut
paste
undo
redo
print
backspace
exit

Enter command: insert hello
Text inserted successfully!

Enter command: enter
New line inserted successfully!

Enter command: insert world
Text inserted successfully!

Enter command: print

Text Editor Content:
hello
world

Current Cursor:
Line: 2
Position: 5
Text: world
*/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "text_editor.h"

// Insert text at the current cursor position
int insert_text(TextEditor *editor, const char *text)
{
    if (editor == NULL || text == NULL || text[0] == '\0')
    {
        return 0;
    }

    // Create an empty line if the document has no lines
    if (editor->cursor == NULL)
    {
        if (!insert_line(editor, ""))
        {
            return 0;
        }
    }

    int old_len = strlen(editor->cursor->data);
    int text_len = strlen(text);
    int pos = editor->cursorPos;

    // Validate the cursor position
    if (pos < 0 || pos > old_len)
    {
        return 0;
    }

    // Allocate memory for the updated line
    char *new_text = malloc(old_len + text_len + 1);

    if (new_text == NULL)
    {
        return 0;
    }

    // Copy text before the cursor
    memcpy(new_text, editor->cursor->data, pos);

    // Insert the new text at the cursor position
    memcpy(new_text + pos, text, text_len);

    // Copy the remaining text after the inserted text
    strcpy(new_text + pos + text_len, editor->cursor->data + pos);

    // Save the current state before modifying the line
    if (!save_undo_state(editor))
    {
        free(new_text);
        return 0;
    }

    // Replace the old line with the updated line
    free(editor->cursor->data);
    editor->cursor->data = new_text;

    // Move the cursor after the inserted text
    editor->cursorPos += text_len;

    return 1;
}

// Delete the specified number of characters from the cursor
int delete_text(TextEditor *editor, int count)
{
    if (editor == NULL || editor->cursor == NULL || count <= 0)
    {
        return 0;
    }

    int len = strlen(editor->cursor->data);

    // Validate the cursor position
    if (editor->cursorPos < 0 || editor->cursorPos >= len)
    {
        return 0;
    }

    // Limit deletion to the available characters
    if (count > len - editor->cursorPos)
    {
        count = len - editor->cursorPos;
    }

    // Save the current state before deletion
    if (!save_undo_state(editor))
    {
        return 0;
    }

    // Shift the remaining characters to the left
    memmove(editor->cursor->data + editor->cursorPos,editor->cursor->data + editor->cursorPos + count, len - editor->cursorPos - count + 1);

    return 1;
}

// Free all action strings stored in a stack
void clear_stack(DynamicArrayStack *stack)
{
    if (stack == NULL)
    {
        return;
    }

    // Free every snapshot stored in the stack
    for (int i = 0; i < stack->size; i++)
    {
        free(stack->actions[i].text);
    }

    // Reset the stack size
    stack->size = 0;
}

// Clear undo and redo history
void clear_history(TextEditor *editor)
{
    if (editor == NULL)
    {
        return;
    }

    clear_stack(&editor->undoStack);
    clear_stack(&editor->redoStack);
}

// Close the current document and release its memory
void close_document(TextEditor *editor)
{
    if (editor == NULL)
    {
        return;
    }

    Node *temp = editor->head;

    // Free every node in the doubly linked list
    while (temp != NULL)
    {
        Node *next = temp->next;

        free(temp->data);
        free(temp);

        temp = next;
    }

    // Reset document pointers
    editor->head = NULL;
    editor->tail = NULL;
    editor->cursor = NULL;

    // Reset cursor position
    editor->cursorLine = 0;
    editor->cursorPos = 0;

    // Clear clipboard memory
    free(editor->clipboard);
    editor->clipboard = NULL;

    // Remove previous undo and redo history
    clear_history(editor);
}

// Release all memory used by the editor
void free_editor(TextEditor *editor)
{
    if (editor == NULL)
    {
        return;
    }

    // Release document, clipboard and history memory
    close_document(editor);

    // Free the dynamically allocated stack arrays
    free(editor->undoStack.actions);
    free(editor->redoStack.actions);

    editor->undoStack.actions = NULL;
    editor->redoStack.actions = NULL;
}

// Main function
int main(void)
{
    TextEditor editor;
    char input[1024];

    // Initialize the text editor and its stacks
    init_editor(&editor);

    // Create the initial empty line
    if (editor.undoStack.actions == NULL || editor.redoStack.actions == NULL || !insert_line(&editor, ""))
    {
        printf("Unable to initialize text editor.\n");
        free_editor(&editor);
        return 1;
    }

    // Display available commands
    printf("\n========== TEXT EDITOR ==========\n");
    printf("Available Commands:\n");
    printf("insert <text>       - Insert text at cursor\n");
    printf("delete <num_chars>  - Delete characters from cursor\n");
    printf("enter               - Insert a new line\n");
    printf("left                - Move cursor left\n");
    printf("right               - Move cursor right\n");
    printf("up                  - Move cursor up\n");
    printf("down                - Move cursor down\n");
    printf("backspace           - Delete character before cursor\n");
    printf("open <filename>     - Open a file\n");
    printf("save <filename>     - Save the document\n");
    printf("close               - Close current document\n");
    printf("find <word>         - Search for a word\n");
    printf("replace <old> <new> - Replace a word\n");
    printf("copy                - Copy current line\n");
    printf("cut                 - Cut current line\n");
    printf("paste               - Paste copied line\n");
    printf("undo                - Undo last operation\n");
    printf("redo                - Redo last undone operation\n");
    printf("print               - Display document\n");
    printf("exit                - Close editor\n");
    printf("=================================\n");

    // Continuously read and process user commands
    while (1)
    {
        printf("\nEnter command: ");

        // Read the command from the user
        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            break;
        }

        // Remove the newline character
        input[strcspn(input, "\n")] = '\0';

        // Remove trailing spaces and tabs
        int len = strlen(input);

        while (len > 0 &&(input[len - 1] == ' ' || input[len - 1] == '\t'))
        {
            input[--len] = '\0';
        }

        // Handle insert command
        if (strcmp(input, "insert") == 0)
        {
            printf("Usage: insert <text>\n");
        }
        else if (strncmp(input, "insert ", 7) == 0)
        {
            if (insert_text(&editor, input + 7))
            {
                printf("Text inserted successfully!\n");
            }
            else
            {
                printf("Unable to insert text.\n");
            }
        }

        // Handle delete command
        else if (strcmp(input, "delete") == 0)
        {
            printf("Usage: delete <num_chars>\n");
        }
        else if (strncmp(input, "delete ", 7) == 0)
        {
            char *end;
            long count = strtol(input + 7, &end, 10);

            // Validate the number of characters
            if (end == input + 7 || *end != '\0' ||
                count <= 0 || count > INT_MAX)
            {
                printf("Usage: delete <positive_number>\n");
            }
            else if (delete_text(&editor, (int)count))
            {
                printf("Text deleted successfully!\n");
            }
            else
            {
                printf("No characters available to delete.\n");
            }
        }

        // Handle new line insertion
        else if (strcmp(input, "enter") == 0)
        {
            if (insert_new_line(&editor))
            {
                printf("New line inserted successfully!\n");
            }
            else
            {
                printf("Unable to insert new line.\n");
            }
        }

        // Handle cursor movement
        else if (strcmp(input, "left") == 0)
        {
            move_cursor_left(&editor);
            display_cursor(&editor);
        }
        else if (strcmp(input, "right") == 0)
        {
            move_cursor_right(&editor);
            display_cursor(&editor);
        }
        else if (strcmp(input, "up") == 0)
        {
            move_cursor_up(&editor);
            display_cursor(&editor);
        }
        else if (strcmp(input, "down") == 0)
        {
            move_cursor_down(&editor);
            display_cursor(&editor);
        }

        // Handle file opening
        else if (strncmp(input, "open ", 5) == 0)
        {
            if (open_file(&editor, input + 5))
            {
                clear_history(&editor);
                printf("File opened successfully!\n");
            }
        }

        // Handle file saving
        else if (strncmp(input, "save ", 5) == 0)
        {
            if (save_file(&editor, input + 5))
            {
                printf("File saved successfully!\n");
            }
        }

        // Handle document closing
        else if (strcmp(input, "close") == 0)
        {
            close_document(&editor);
            printf("Document closed successfully!\n");
        }

        // Handle search command
        else if (strcmp(input, "find") == 0)
        {
            printf("Usage: find <word>\n");
        }
        else if (strncmp(input, "find ", 5) == 0)
        {
            search_text(&editor, input + 5);
        }

        // Handle replace command
        else if (strcmp(input, "replace") == 0)
        {
            printf("Usage: replace <old_word> <new_word>\n");
        }
        else if (strncmp(input, "replace ", 8) == 0)
        {
            char old_word[100];
            char new_word[100];

            // Read the old and new words
            if (sscanf(input + 8, "%99s %99s", old_word, new_word) != 2)
            {
                printf("Usage: replace <old_word> <new_word>\n");
            }
            else
            {
                int count = replace_text(&editor, old_word, new_word);

                if (count > 0)
                {
                    printf("Replaced %d occurrence(s).\n", count);
                }
                else
                {
                    printf("Word not found or replacement failed.\n");
                }
            }
        }

        // Handle copy command
        else if (strcmp(input, "copy") == 0)
        {
            if (copy_line(&editor))
            {
                printf("Line copied successfully!\n");
            }
            else
            {
                printf("Unable to copy line.\n");
            }
        }

        // Handle cut command
        else if (strcmp(input, "cut") == 0)
        {
            if (cut_line(&editor))
            {
                printf("Line cut successfully!\n");
            }
            else
            {
                printf("Unable to cut line.\n");
            }
        }

        // Handle paste command
        else if (strcmp(input, "paste") == 0)
        {
            if (paste_line(&editor))
            {
                printf("Line pasted successfully!\n");
            }
            else
            {
                printf("Unable to paste line.\n");
            }
        }

        // Handle undo command
        else if (strcmp(input, "undo") == 0)
        {
            if (undo(&editor))
            {
                printf("Undo successful!\n");
            }
            else
            {
                printf("Nothing to undo.\n");
            }
        }

        // Handle redo command
        else if (strcmp(input, "redo") == 0)
        {
            if (redo(&editor))
            {
                printf("Redo successful!\n");
            }
            else
            {
                printf("Nothing to redo.\n");
            }
        }

        // Display the document and cursor position
        else if (strcmp(input, "print") == 0)
        {
            printf("\nText Editor Content:\n");
            display_lines(&editor);
            display_cursor(&editor);
        }

        // Handle backspace command
        else if (strcmp(input, "backspace") == 0)
        {
            if (backspace_character(&editor))
            {
                printf("Backspace successful!\n");
            }
            else
            {
                printf("Unable to perform backspace.\n");
            }
        }

        // Exit the text editor
        else if (strcmp(input, "exit") == 0)
        {
            printf("Closing Text Editor...\n");
            break;
        }

        // Handle invalid commands
        else if (input[0] != '\0')
        {
            printf("Unknown command. Please try again.\n");
        }
    }

    // Release allocated memory before exiting
    free_editor(&editor);

    return 0;
}
