#include "view/ConsoleView.h"

#include <iostream>
#include "core/VcsException.h"

ConsoleView::ConsoleView(RepositoryService &repository, WorkspaceService &workspace, CommitService &commits,
                         HistoryService &history, BranchService &branches, MergeService &merges,
                         RemoteService &remotes)
    : repository(repository), workspace(workspace), commits(commits), history(history), branches(branches), merges(merges), remotes(remotes) {}

MyArrayList<std::string> ConsoleView::split(const std::string &line) const
{
    MyArrayList<std::string> words;
    std::string current;
    bool insideQuotes = false;
    bool started = false;

    for (char c : line)
    {
        if (c == '"')
        {
            insideQuotes = !insideQuotes;
            started = true;
        }
        else if (!insideQuotes && (c == ' ' || c == '\t' || c == '\r'))
        {
            if (started)
                words.add(current);
            current.clear();
            started = false;
        }
        else
        {
            current += c;
            started = true;
        }
    }

    if (insideQuotes)
        throw VcsException("Missing closing quote");
    if (started)
        words.add(current);
    return words;
}

void ConsoleView::execute(const MyArrayList<std::string> &words)
{
    if (words.size() == 1 && words.get(0) == "help")
    {
        printHelp();
        return;
    }
    if (words.size() < 2 || words.get(0) != "git")
        throw VcsException("Unknown command. Type help");

    const std::string &command = words.get(1);

    if (command == "init" && words.size() == 2)
    {
        std::string path = repository.init();
        std::cout << "Initialized empty repository in " << path << std::endl;
    }
    else if (command == "register" && words.size() == 4)
    {
        repository.registerUser(words.get(2), words.get(3));
        std::cout << "Author set to " << words.get(2) << " <" << words.get(3) << ">" << std::endl;
    }
    else if (command == "add" && words.size() == 3)
    {
        workspace.add(words.get(2));
    }
    else if (command == "status" && words.size() == 2)
    {
        printStatus(workspace.status());
    }
    else if (command == "commit" && words.size() == 4 && words.get(2) == "-m")
    {
        std::string result = commits.commit(words.get(3));
        std::cout << result << std::endl;
    }
    else if (command == "rm" && words.size() == 3)
    {
        workspace.removeFile(words.get(2));
    }
    else if (command == "ls-files" && words.size() == 2)
    {
        MyArrayList<std::string> tracked = workspace.listFiles();
        for (int i = 0; i < tracked.size(); i++)
            std::cout << tracked.get(i) << std::endl;
    }
    else if (command == "restore" && words.size() == 3 && words.get(2) != "--staged")
    {
        workspace.restore(words.get(2));
    }
    else if (command == "restore" && words.size() == 4 && words.get(2) == "--staged")
    {
        workspace.unstage(words.get(3));
    }
    else if (command == "log" && words.size() == 2)
    {
        printLines(history.log());
    }
    else if (command == "show" && words.size() == 3)
    {
        printLines(history.show(words.get(2)));
    }
    else if (command == "search" && words.size() == 3)
    {
        printLines(history.search(words.get(2)));
    }
    else if (command == "branch" && words.size() == 2)
    {
        printLines(branches.list());
    }
    else if (command == "branch" && words.size() == 3)
    {
        branches.create(words.get(2));
    }
    else if (command == "checkout" && words.size() == 3)
    {
        std::string result = branches.checkout(words.get(2));
        std::cout << result << std::endl;
    }
    else if (command == "merge" && words.size() == 3 && words.get(2) == "--abort")
    {
        merges.abort();
        std::cout << "Merge aborted" << std::endl;
    }
    else if (command == "merge" && words.size() == 3)
    {
        printLines(merges.merge(words.get(2)));
    }
    else if (command == "conflict" && words.size() == 6 && words.get(2) == "resolve" && words.get(4) == "--use")
    {
        std::string result = merges.resolve(words.get(3), words.get(5));
        std::cout << result << std::endl;
    }
    else if (command == "revert" && words.size() == 3)
    {
        std::string result = commits.revert(words.get(2));
        std::cout << result << std::endl;
    }
    else if (command == "remote" && words.size() == 3)
    {
        remotes.setRemote(words.get(2));
    }
    else if (command == "clone" && words.size() == 4)
    {
        std::string result = remotes.clone(words.get(2), words.get(3));
        std::cout << "Cloned into " << result << std::endl;
    }
    else if (command == "push" && words.size() == 3)
    {
        std::string result = remotes.push(words.get(2));
        std::cout << result << std::endl;
    }
    else if (command == "pull" && words.size() == 3)
    {
        std::string result = remotes.pull(words.get(2));
        std::cout << result << std::endl;
    }
    else if (command == "pull-request")
    {
        executePullRequest(words);
    }
    else
    {
        if (command != "clone" && command != "init")
            repository.requireRepository();
        throw VcsException("Unknown command or wrong syntax. Type help");
    }
}

void ConsoleView::printHelp() const
{
    std::cout << "git init" << std::endl;
    std::cout << "git register <name> <email>" << std::endl;
    std::cout << "git add <path | .>" << std::endl;
    std::cout << "git status" << std::endl;
    std::cout << "git commit -m <message>" << std::endl;
    std::cout << "git rm <file_path>" << std::endl;
    std::cout << "git ls-files" << std::endl;
    std::cout << "git restore [--staged] <file_path>" << std::endl;
    std::cout << "git log" << std::endl;
    std::cout << "git show <commit_id>" << std::endl;
    std::cout << "git search <keyword>" << std::endl;
    std::cout << "git branch [<name>]" << std::endl;
    std::cout << "git checkout <branch | commit_id>" << std::endl;
    std::cout << "git merge <source_branch>" << std::endl;
    std::cout << "git merge --abort" << std::endl;
    std::cout << "git conflict resolve <file_path> --use <ours | theirs | manual>" << std::endl;
    std::cout << "git revert <commit_id>" << std::endl;
    std::cout << "git remote <remote_path>" << std::endl;
    std::cout << "git clone <remote_path> <local_path>" << std::endl;
    std::cout << "git push <branch>" << std::endl;
    std::cout << "git pull <branch>" << std::endl;
    std::cout << "git pull-request <source> <target> -m <title>" << std::endl;
    std::cout << "git pull-request --list | --accept <id> | --reject <id>" << std::endl;
    std::cout << "help" << std::endl;
    std::cout << "exit" << std::endl;
}

void ConsoleView::run()
{
    std::string line;
    while (true)
    {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line))
            break;
        try
        {
            MyArrayList<std::string> words = split(line);
            if (words.isEmpty())
                continue;
            if (words.size() == 1 && words.get(0) == "exit")
                break;
            execute(words);
        }
        catch (const VcsException &error)
        {
            std::cout << "Error: " << error.what() << std::endl;
        }
        catch (const std::exception &error)
        {
            std::cout << "Unexpected error: " << error.what() << std::endl;
        }
    }
}

void ConsoleView::printSection(const std::string &title, const MyArrayList<std::string> &items) const
{
    if (items.isEmpty())
        return;
    std::cout << title << ":" << std::endl;
    for (int i = 0; i < items.size(); i++)
        std::cout << "    " << items.get(i) << std::endl;
}

void ConsoleView::printStatus(const StatusReport &report) const
{
    if (report.branch.empty())
        std::cout << "HEAD detached at " << report.detachedCommitId << std::endl;
    else
        std::cout << "On branch " << report.branch << std::endl;
    if (report.mergeInProgress)
        std::cout << "Merge in progress" << std::endl;

    printSection("Staged", report.staged);
    printSection("Modified", report.modified);
    printSection("Deleted", report.deleted);
    printSection("Untracked", report.untracked);

    if (report.staged.isEmpty() && report.modified.isEmpty() &&
        report.deleted.isEmpty() && report.untracked.isEmpty())
        std::cout << "Working area clean" << std::endl;
}

void ConsoleView::printLines(const MyArrayList<std::string> &lines) const
{
    for (int i = 0; i < lines.size(); i++)
        std::cout << lines.get(i) << std::endl;
}

void ConsoleView::executePullRequest(const MyArrayList<std::string> &words)
{
    if (words.size() == 3 && words.get(2) == "--list")
    {
        printLines(remotes.listRequests());
    }
    else if (words.size() == 4 && words.get(2) == "--accept")
    {
        remotes.acceptRequest(words.get(3));
        std::cout << "Pull request merged" << std::endl;
    }
    else if (words.size() == 4 && words.get(2) == "--reject")
    {
        remotes.rejectRequest(words.get(3));
        std::cout << "Pull request rejected" << std::endl;
    }
    else if (words.size() == 6 && words.get(4) == "-m")
    {
        int id = remotes.createRequest(words.get(2), words.get(3), words.get(5));
        std::cout << "Created pull request #" << id << std::endl;
    }
    else
    {
        throw VcsException("Wrong syntax. Type help");
    }
}
