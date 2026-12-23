#include <iostream>
#include <ctime>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

struct related_Pages {
    int R_ID;
    string URL;
    string title;
    related_Pages* next;
};

struct Page {
    int P_ID;
    string URL;
    string title;
    time_t visitedAt;
    Page* prev, * next;
    related_Pages* rP_head;
};

struct pages_History {
    Page* head, * tail;
};

struct bookMarkNode {
    Page* page;
    bool favorite;
    int visitCount;
    time_t lastVisited;
    bookMarkNode* prev, * next;
};

struct bookMarkList {
    bookMarkNode* head, * tail;
};

// Date helpers: preserve MSVC's secure CRT and support other C++ compilers.
static int parseDateFields(const string& value, int* day, int* month, int* year,
                           int* hour, int* minute) {
#ifdef _MSC_VER
    return sscanf_s(value.c_str(), "%d/%d/%d %d:%d", day, month, year, hour, minute);
#else
    return std::sscanf(value.c_str(), "%d/%d/%d %d:%d", day, month, year, hour, minute);
#endif
}

static tm toLocalTime(time_t value) {
    tm result{};
#ifdef _MSC_VER
    localtime_s(&result, &value);
#else
    if (const tm* converted = std::localtime(&value)) {
        result = *converted;
    }
#endif
    return result;
}

time_t stringToTime(string dateStr) {
    struct tm timeinfo = {};

    int parsed = parseDateFields(dateStr,
        &timeinfo.tm_mday, &timeinfo.tm_mon, &timeinfo.tm_year,
        &timeinfo.tm_hour, &timeinfo.tm_min);
    if (parsed != 5) return static_cast<time_t>(-1);

    timeinfo.tm_mon -= 1;
    timeinfo.tm_year -= 1900;
    timeinfo.tm_sec = 0;

    timeinfo.tm_isdst = -1;

    return mktime(&timeinfo);
}

string getCurrentDateTime() {
    time_t now = time(NULL);
    tm localTime = toLocalTime(now);

    char buffer[20];
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M", &localTime);

    return string(buffer);
}

string timeToString(time_t time) {
    tm localTime = toLocalTime(time);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M", &localTime);
    return string(buffer);
}

bool isValidDate(string dateStr) {
    if (dateStr.size() != 16) return false;
    int d, m, y, h, min;

    int parsed = parseDateFields(dateStr, &d, &m, &y, &h, &min);
    if (parsed != 5) return false;
    if (d < 1 || d > 31) return false;
    if (m < 1 || m > 12) return false;
    if (y < 1900) return false;
    if (h < 0 || h > 23) return false;
    if (min < 0 || min > 59) return false;
    return true;
}

bool isValidURL(string url) {
    if ((url.rfind("http://", 0) == 0 || url.rfind("https://", 0) == 0) &&
        url.size() >= 4 && url.substr(url.size() - 4) == ".com") {
        return true;
    }
    return false;
}

void parseFile(string filename, pages_History* history, bookMarkList* bookmarks) {
    ifstream inputFile(filename);

    if (!inputFile.is_open()) {
        cout << "Error: Could not open file " << filename << endl;
        return;
    }
    history->head = NULL;
    history->tail = NULL;
    bookmarks->head = NULL;
    bookmarks->tail = NULL;

    string line;
    Page* currentPage = NULL;

    while (getline(inputFile, line)) {

        if (line.empty()) continue;

        if (line[0] == '-') {

            line = line.substr(1);

            int pID;
            string url, title, dateTime;

            size_t pos = 0;
            size_t comma = line.find(',');
            pID = stoi(line.substr(pos, comma - pos));
            pos = comma + 2;

            comma = line.find(',', pos);
            url = line.substr(pos, comma - pos);
            pos = comma + 2;

            comma = line.find(',', pos);
            title = line.substr(pos, comma - pos);
            pos = comma + 2;

            dateTime = line.substr(pos);
            time_t visitTime = stringToTime(dateTime);

            Page* newPage = new Page();
            newPage->P_ID = pID;
            newPage->URL = url;
            newPage->title = title;
            newPage->visitedAt = visitTime;
            newPage->prev = NULL;
            newPage->next = NULL;
            newPage->rP_head = NULL;

            if (history->head == NULL) {
                history->head = history->tail = newPage;
            }
            else {
                history->tail->next = newPage;
                newPage->prev = history->tail;
                history->tail = newPage;
            }

            currentPage = newPage;
        }
        else if (line[0] == '*') {

            if (currentPage == NULL) {
                cout << "Error: Related page without a parent page" << endl;
                continue;
            }

            line = line.substr(1);
            int rID;
            string url, title;

            size_t pos = 0;
            size_t comma = line.find(',');
            rID = stoi(line.substr(pos, comma - pos));
            pos = comma + 2;

            comma = line.find(',', pos);
            url = line.substr(pos, comma - pos);
            pos = comma + 2;

            title = line.substr(pos);

            related_Pages* newRelated = new related_Pages();
            newRelated->R_ID = rID;
            newRelated->URL = url;
            newRelated->title = title;
            newRelated->next = NULL;

            if (currentPage->rP_head == NULL) {
                currentPage->rP_head = newRelated;
            }
            else {
                related_Pages* temp = currentPage->rP_head;
                while (temp->next != NULL) {
                    temp = temp->next;
                }
                temp->next = newRelated;
            }

        }
        else if (line[0] == '#') {

            if (currentPage == NULL) {
                cout << "Error: Bookmark without a parent page" << endl;
                continue;
            }

            line = line.substr(1);

            string favorite;
            int visitCount;
            string dateTime;

            size_t pos = 0;
            size_t comma = line.find(',');
            favorite = line.substr(pos, comma - pos);
            pos = comma + 2;

            comma = line.find(',', pos);
            visitCount = stoi(line.substr(pos, comma - pos));
            pos = comma + 2;

            dateTime = line.substr(pos);
            time_t lastVisitTime = stringToTime(dateTime);

            bookMarkNode* newBookmark = new bookMarkNode();
            newBookmark->page = currentPage;
            newBookmark->favorite = (favorite == "yes") ? true : false;
            newBookmark->visitCount = visitCount;
            newBookmark->lastVisited = lastVisitTime;
            newBookmark->prev = NULL;
            newBookmark->next = NULL;

            if (bookmarks->head == NULL) {
                bookmarks->head = bookmarks->tail = newBookmark;
            }
            else {
                bookmarks->tail->next = newBookmark;
                newBookmark->prev = bookmarks->tail;
                bookmarks->tail = newBookmark;
            }
        }
    }
    inputFile.close();
}

void createOpenPage(pages_History* history, Page p) {
    Page* temp = history->head;

    while (temp != NULL) {
        if (temp->URL == p.URL) {
            cout << "\nPage already exists. Opening existing page entry...\n";

            string date = getCurrentDateTime();
            temp->visitedAt = stringToTime(date);

            cout << "Page ID: " << temp->P_ID << endl;
            cout << "URL: " << temp->URL << endl;
            cout << "Title: " << temp->title << endl;
            cout << "Opened at: " << timeToString(temp->visitedAt) << endl;

            if (temp->rP_head != NULL) {
                cout << "Related pages:\n";
                related_Pages* rp = temp->rP_head;
                while (rp != NULL) {
                    cout << "ID: " << rp->R_ID ;
                    cout << "URL: " << rp->URL ;
                    cout << "Title: " << rp->title ;
                    rp = rp->next;
                }
            }
            return;
        }
        temp = temp->next;
    }

    cout << "Enter Page Title: ";
    if (!getline(cin, p.title)) return;

    Page* newPage = new Page;

    int newID = (history->tail == NULL ? 1 : history->tail->P_ID + 1);
    newPage->P_ID = newID;

    newPage->URL = p.URL;
    newPage->title = p.title;

    string date = getCurrentDateTime();
    newPage->visitedAt = stringToTime(date);

    newPage->prev = history->tail;
    newPage->next = NULL;

    int n = 0;
    cout << "How many related pages? ";
    if (!(cin >> n) || n < 0) {
        if (!cin.eof()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid number of related pages." << endl;
        }
        delete newPage;
        return;
    }
    cin.ignore(10000, '\n');

    related_Pages* relatedPages = NULL;
    related_Pages* tail = NULL;
    auto cancelPage = [&]() {
        while (relatedPages != NULL) {
            related_Pages* next = relatedPages->next;
            delete relatedPages;
            relatedPages = next;
        }
        delete newPage;
    };

    for (int i = 0; i < n; i++) {
        related_Pages* rp = new related_Pages();

        rp->R_ID = i + 1;

        cout << "Related page " << (i + 1) << ":\n";
        do {
            cout << "Enter Page URL: ";
            if (!getline(cin, rp->URL)) {
                delete rp;
                cancelPage();
                return;
            }

            if (isValidURL(rp->URL) == false)
                cout << "Invalid URL. Must start with http:// or https:// and end with .com. Try again." << endl;
        } while (isValidURL(rp->URL) == false);

        cout << "Enter Title: ";
        if (!getline(cin, rp->title)) {
            delete rp;
            cancelPage();
            return;
        }

        rp->next = NULL;

        if (relatedPages == NULL) {
            relatedPages = tail = rp;
        }
        else {
            tail->next = rp;
            tail = rp;
        }
    }

    newPage->rP_head = relatedPages;

    if (history->head == NULL) {
        history->head = history->tail = newPage;
    }
    else {
        history->tail->next = newPage;
        history->tail = newPage;
    }

    cout << "\nNew page created and opened!\n";
    cout << "Page ID: " << newPage->P_ID << endl;
    cout << "URL: " << newPage->URL << endl;
    cout << "Title: " << newPage->title << endl;
    cout << "Opened at: " << timeToString(newPage->visitedAt) << endl;

    if (newPage->rP_head != NULL) {
        cout << "Related pages:\n";
        related_Pages* rp = newPage->rP_head;
        while (rp != NULL) {
            cout << "ID: " << rp->R_ID
                << ", URL: " << rp->URL
                << ", Title: " << rp->title << endl;
            rp = rp->next;
        }
    }
}

pages_History removePageDate(pages_History list, bookMarkList* bmlist, time_t date) {
    bookMarkNode* bm = bmlist->head;
    while (bm != NULL) {
        if (bm->page != NULL && bm->page->visitedAt < date) {

            bookMarkNode* next_bm = bm->next;

            if (bm->prev != NULL) {
                bm->prev->next = bm->next;
            }
            else {
                bmlist->head = bm->next;
            }

            if (bm->next != NULL) {
                bm->next->prev = bm->prev;
            }
            else {
                bmlist->tail = bm->prev;
            }
            delete bm;
            bm = next_bm;
        }
        else {
            bm = bm->next;
        }
    }

    Page* curr = list.head;
    while (curr != NULL) {
        if (curr->visitedAt < date) {
            related_Pages* rp = curr->rP_head;
            while (rp != NULL) {
                related_Pages* temp = rp;
                rp = rp->next;
                delete temp;
            }

            Page* next_curr = curr->next;

            if (curr->prev != NULL) {
                curr->prev->next = curr->next;
            }
            else {
                list.head = curr->next;
            }

            if (curr->next != NULL) {
                curr->next->prev = curr->prev;
            }
            else {
                list.tail = curr->prev;
            }

            delete curr;
            curr = next_curr;


            if (list.head == NULL) {
                return list;
            }
        }
        else {
            curr = curr->next;
        }
    }

    cout << "Pages older than " << timeToString(date) << " have been removed." << endl;
    return list;
}

Page* most_related_page(pages_History list) {
    Page* curr = list.head;
    if (curr == NULL) {
        cout << "List Empty";
        return curr;
    }
    int max = 0;
    Page* mrp = NULL;

    while (curr != NULL) {
        int count = 0;
        related_Pages* rp = curr->rP_head;
        while (rp != NULL) {
            count++;
            rp = rp->next;
        }
        if (count > max) {
            max = count;
            mrp = curr;
        }
        curr = curr->next;
    }
    return mrp;
}

pages_History deletePage(pages_History list, bookMarkList* bmlist, Page* p) {
    if (list.head == NULL) {
        cout << "No Pages Available";
        return list;
    }
    if (p == NULL) {
        cout << "Error: Invalid page" << endl;
        return list;
    }

    bookMarkNode* bm = bmlist->head;
    while (bm != NULL) {
        bookMarkNode* next_bm = bm->next;

        if (bm->page == p) {

            if (bm->prev != NULL) {
                bm->prev->next = bm->next;
            }
            else {
                bmlist->head = bm->next;
            }

            if (bm->next != NULL) {
                bm->next->prev = bm->prev;
            }
            else {
                bmlist->tail = bm->prev;
            }
            delete bm;
        }
        bm = next_bm;
    }

    Page* curr = list.head;
    while (curr != NULL) {
        if (curr == p) {

            related_Pages* rp = curr->rP_head;
            while (rp != NULL) {
                related_Pages* temp = rp;
                rp = rp->next;
                delete temp;
            }

            if (curr->prev != NULL) {
                curr->prev->next = curr->next;
            }
            else {
                list.head = curr->next;
            }

            if (curr->next != NULL) {
                curr->next->prev = curr->prev;
            }
            else {
                list.tail = curr->prev;
            }

            delete curr;
            return list;
        }
        curr = curr->next;
    }


    return list;
}

bookMarkNode* split(bookMarkNode* head) {
    if (head == NULL || head->next == NULL) {
        return NULL;
    }
    bookMarkNode* fast = head->next;
    bookMarkNode* slow = head;

    while (fast != NULL) {
        fast = fast->next;
        if (fast != NULL) {
            slow = slow->next;
            fast = fast->next;
        }
    }

    bookMarkNode* second_half = slow->next;


    if (second_half != NULL) {
        second_half->prev = NULL;
    }
    slow->next = NULL;

    return second_half;
}

bookMarkNode* merge(bookMarkNode* a, bookMarkNode* b) {
    if (a == NULL) return b;
    if (b ==NULL) return a;

    bookMarkNode* result = NULL;


    if (a->lastVisited < b->lastVisited) {
        result = a;
        result->next = merge(a->next, b);
    }
    else {
        result = b;
        result->next = merge(a, b->next);
    }


    if (result->next != NULL) {
        result->next->prev = result;
    }

    return result;
}

bookMarkNode* mergeSortBookmarks(bookMarkNode* head) {
    if (head == NULL || head->next == NULL) {
        return head;
    }

    bookMarkNode* second_half = split(head);

    head = mergeSortBookmarks(head);
    second_half = mergeSortBookmarks(second_half);

    return merge(head, second_half);
}

void getRecentBookmarks(bookMarkList list, int N) {
    if (list.head == NULL) {
        cout << "No bookmarks to show." << endl;
        return;
    }
    bookMarkNode* sorted_head = mergeSortBookmarks(list.head);

    bookMarkNode* curr = sorted_head;
    int count = 0;
    int validCount = 0;


    bookMarkNode* tmp = sorted_head;
    while (tmp != NULL) {
        if (tmp->page != NULL)
            validCount++;
        tmp = tmp->next;
    }

    if (N > validCount) {
        cout << "\nOnly " << validCount << " valid bookmarks available." << endl;
        N = validCount;
    }

    bookMarkNode* sorted_tail = sorted_head;
    while (sorted_tail != NULL && sorted_tail->next != NULL) {
        sorted_tail = sorted_tail->next;
    }
    cout << "\n--- Top " << N << " Recent Bookmarks ---" << endl;

    curr = sorted_tail;
    while (curr != NULL && count < N) {
        if (curr->page != NULL) {

            string timeStr = timeToString(curr->lastVisited);

            cout << (count + 1) << ". " << curr->page->title
                << " (Visited: " << timeStr << ", Count: " << curr->visitCount << ")" << endl;
            count++;
        }
        curr = curr->prev;
    }

    if (count == 0) {
        cout << "No valid bookmarks found." << endl;
    }

    list.head = sorted_head;
    list.tail = sorted_tail;

}

void searchHistory(pages_History list, string sub) {
    Page* curr = list.head;
    bool found = false;
    cout << "\n--- Search Results for '" << sub << "' ---" << endl;

    if (curr == NULL) {
        cout << "History is empty. Nothing to search." << endl;
        return;
    }

    while (curr != NULL) {

        if (curr->URL.find(sub) != string::npos) {
            cout << "Found: [" << curr->P_ID << "] " << curr->title << " (" << curr->URL << ")" << endl;
            found = true;
        }
        curr = curr->next;
    }

    if (!found) {
        cout << "No pages found matching that query." << endl;
    }
}

void removeLeastVisitedBookmark(bookMarkList* list) {
    if (list->head == NULL) {
        cout << "Bookmark list is empty." << endl;
        return;
    }

    bookMarkNode* curr = list->head;
    bookMarkNode* minNode = NULL;

    int minCount = -1;

    while (curr != NULL) {

        if (curr->page != NULL) {


            if (minNode == NULL || curr->visitCount < minCount) {
                minCount = curr->visitCount;
                minNode = curr;
            }
        }
        curr = curr->next;
    }

    if (minNode == NULL) {
        cout << "No valid bookmarks found to remove." << endl;
        return;
    }

    cout << "Removing least visited bookmark: " << minNode->page->title
        << " (Visits: " << minNode->visitCount << ")" << endl;


    if (minNode == list->head) {
        list->head = minNode->next;
    }
    else {
        minNode->prev->next = minNode->next;
    }

    if (minNode == list->tail) {
        list->tail = minNode->prev;
    }
    else {
        minNode->next->prev = minNode->prev;
    }


    if (list->head != NULL) list->head->prev = NULL;
    if (list->tail != NULL) list->tail->next = NULL;

    delete minNode;
}

void saveToFile(string filename, pages_History history, bookMarkList bookmarks) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        cout << "Error opening file for writing. Check permissions." << endl;
        return;
    }

    Page* curr = history.head;
    while (curr != NULL) {

        outFile << "-" << curr->P_ID << ", " << curr->URL << ", "
            << curr->title << ", " << timeToString(curr->visitedAt) << endl;


        related_Pages* rp = curr->rP_head;
        while (rp != NULL) {
            outFile << "*" << rp->R_ID << ", " << rp->URL << ", " << rp->title << endl;
            rp = rp->next;
        }


        bookMarkNode* bm = bookmarks.head;
        while (bm != NULL) {
            if (bm->page == curr) {
                string fav = (bm->favorite) ? "yes" : "no";

                outFile << "#" << fav << ", " << bm->visitCount << ", "
                    << timeToString(bm->lastVisited) << endl;

            }
            bm = bm->next;
        }

        curr = curr->next;
    }

    outFile.close();
    cout << "Data saved to " << filename << " successfully." << endl;
}


void Menu(pages_History* history, bookMarkList* bookMarkList) {
    int choice;
    bool running = true;
    while (running) {
        cout << "\n===== BROWSER NAVIGATION SYSTEM =====" << endl;
        cout << "1. Create/Open New Page" << endl;
        cout << "2. Remove Pages Older Than Date" << endl;
        cout << "3. Find Most Related Page" << endl;
        cout << "4. Delete Specific Page" << endl;
        cout << "5. Recent Bookmarks" << endl;
        cout << "6. Search History (URL Substring)" << endl;
        cout << "7. Remove Least Visited Bookmark" << endl;
        cout << "8. Save and Exit" << endl;
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            if (cin.eof()) break;
            cout << "Invalid input. Please enter a number." << endl;
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }


        switch (choice) {
        case 1: {

            Page* p = new Page;

            cin.ignore(10000, '\n');
            do {
                cout << "Enter Page URL: ";
                if (!getline(cin, p->URL)) { delete p; return; }

                if (isValidURL(p->URL) == false)
                    cout << "Invalid URL. Must start with http:// or https:// and end with .com. Try again." << endl;
            } while (isValidURL(p->URL) == false);


            createOpenPage(history, *p);
            delete p;
            break;
        }
        case 2: {
            if (history->head == NULL) {
                cout << "NO PAGES AVAILABLE" << endl;
                break;
            }
            string dateStr;

            cin.ignore(10000, '\n');

            do {
                cout << "Enter date (DD/MM/YYYY HH:MM): ";
                if (!getline(cin, dateStr)) return;

                if (!isValidDate(dateStr))
                    cout << "Invalid date format. Try again (e.g., 01/01/2025 09:00)." << endl;
            } while (!isValidDate(dateStr));

            time_t Date = stringToTime(dateStr);
            *history = removePageDate(*history, bookMarkList, Date);

            break;
        }
        case 3: {

            if (history->head == NULL) {
                cout << "NO PAGES AVAILABLE" << endl;
                break;
            }
            Page* mostRelated = most_related_page(*history);
            if (mostRelated == NULL) {
                cout << "No pages found in history." << endl;
            }
            else {
                cout << "\nMost Related Page:" << endl;
                cout << "ID: " << mostRelated->P_ID << endl;
                cout << "URL: " << mostRelated->URL << endl;
                cout << "Title: " << mostRelated->title << endl;

                int relatedCount = 0;
                related_Pages* rp = mostRelated->rP_head;
                while (rp != NULL) {
                    relatedCount++;
                    rp = rp->next;
                }
                cout << "Number of Related Pages: " << relatedCount << endl;

                if (relatedCount > 0) {
                    cout << "\nRelated Pages:" << endl;
                    rp = mostRelated->rP_head;
                    int i = 1;
                    while (rp != NULL) {
                        cout << i << ". ID: " << rp->R_ID << ", URL: " << rp->URL
                            << ", Title: " << rp->title << endl;
                        rp = rp->next;
                        i++;
                    }
                }
            }
            break;
        }
        case 4: {

            if (history->head == NULL) {
                cout << "NO PAGES AVAILABLE" << endl;
                break;
            }
            cout << "All Pages:" << endl;
            Page* d = history->head;
            while (d != NULL) {
                cout << d->P_ID << " , " << d->URL << ", " << d->title << " , " << timeToString(d->visitedAt) << endl;
                d = d->next;

            }
            int delID;
            cout << "Enter Page ID to delete: ";
            if (!(cin >> delID)) {
                if (cin.eof()) return;
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid page ID." << endl;
                break;
            }

            Page* target = history->head;
            while (target != NULL && target->P_ID != delID) {
                target = target->next;
            }

            if (target == NULL) {
                cout << "Page with ID " << delID << " not found." << endl;
            }
            else {

                *history = deletePage(*history, bookMarkList, target);
                cout << "Page with ID " << delID << " deleted successfully." << endl;
            }
            break;
        }
        case 5: {

            int n;
            cout << "How many recent bookmarks to show? ";

            if (!(cin >> n) || n <= 0) {
                cout << "Invalid number entered. Showing top 3." << endl;
                cin.clear();

                cin.ignore(10000, '\n');
                n = 3;
            }

            getRecentBookmarks(*bookMarkList, n);
            break;
        }
        case 6: {

            if (history->head == NULL) {
                cout << "NO PAGES AVAILABLE" << endl;
                break;
            }
            string q;
            cout << "Enter search substring: ";

            cin.ignore(10000, '\n');
            getline(cin, q);
            searchHistory(*history, q);
            break;
        }
        case 7: {

            removeLeastVisitedBookmark(bookMarkList);
            break;
        }
        case 8: {

            saveToFile("output.txt", *history, *bookMarkList);
            running = false;
            cout << "Exiting program." << endl;
            break;
        }
        default: {
            cout << "Invalid choice! Please try again." << endl;
            break;
        }
        }
    }
}

int main()
{
    pages_History history;
    history.head = NULL;
    history.tail = NULL;
    bookMarkList bookMarkList;
    bookMarkList.head = NULL;
    bookMarkList.tail = NULL;

    parseFile("input.txt", &history, &bookMarkList);
    Menu(&history, &bookMarkList);

    return 0;
}
