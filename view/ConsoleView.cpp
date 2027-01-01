#include "view/ConsoleView.h"

#include <iostream>
#include "core/VcsException.h"

ConsoleView::ConsoleView(RepositoryService &repository, WorkspaceService &workspace, CommitService &commits,
                         HistoryService &history, BranchService &branches, MergeService &merges,
                         RemoteService &remotes, ResetService &resets)
    : repository(repository), workspace(workspace), commits(commits), history(history), branches(branches), merges(merges), remotes(remotes), resets(resets) {}

int ConsoleView::split(const std::string &line, std::string words[]) const
{
    int count = 0;
    std::string current;
    bool insideQuotes = false;
    bool started = false;

    for (std::size_t i = 0; i <= line.size(); i++)
    {
        bool end = i == line.size();
        char c = end ? ' ' : line[i];
        if (c == '"' && !end)
        {
            insideQuotes = !insideQuotes;
            started = true;
        }
        else if (end || (!insideQuotes && (c == ' ' || c == '\t' || c == '\r')))
        {
            if (end && insideQuotes)
                throw VcsException("Missing closing quote");
            if (started)
            {
                if (count == maxWords)
                    throw VcsException("Too many arguments. Type help");
                words[count] = current;
                count++;
            }
            current.clear();
            started = false;
        }
        else
        {
            current += c;
            started = true;
        }
    }
    return count;
}

void ConsoleView::execute(const std::string words[], int count)
{
    if (count == 1 && words[0] == "help")
    {
        printHelp();
        return;
    }
    if (count < 2 || words[0] != "git")
        throw VcsException("Unknown command. Type help");

    const std::string &command = words[1];

    if (command == "init" && count == 2)
    {
        std::string path = repository.init();
        std::cout << "Initialized empty repository in " << path << std::endl;
    }
    else if (command == "register" && count == 4)
    {
        repository.registerUser(words[2], words[3]);
        std::cout << "Author set to " << words[2] << " <" << words[3] << ">" << std::endl;
    }
    else if (command == "add" && count == 3)
    {
        workspace.add(words[2]);
    }
    else if (command == "status" && count == 2)
    {
        std::cout << workspace.statusText() << std::endl;
    }
    else if (command == "commit" && count == 4 && words[2] == "-m")
    {
        std::string result = commits.commit(words[3]);
        std::cout << result << std::endl;
    }
    else if (command == "rm" && count == 3)
    {
        workspace.removeFile(words[2]);
    }
    else if (command == "ls-files" && count == 2)
    {
        std::string tracked = workspace.listFiles();
        if (!tracked.empty())
            std::cout << tracked << std::endl;
    }
    else if (command == "restore" && count == 3 && words[2] != "--staged")
    {
        workspace.restore(words[2]);
    }
    else if (command == "restore" && count == 4 && words[2] == "--staged")
    {
        workspace.unstage(words[3]);
    }
    else if (command == "undo" || (command == "reset" && count == 3 && words[2] == "--undo"))
    {
        if (command == "undo" && count != 2)
            throw VcsException("Wrong syntax. Type help");
        resets.checkUndo();
        if (confirm())
            std::cout << resets.undo() << std::endl;
    }
    else if (command == "reset" && (count == 3 || count == 4))
    {
        std::string mode = count == 4 ? words[2] : "--mixed";
        const std::string &id = words[count - 1];
        if (mode == "--hard")
        {
            resets.checkReset(id);
            if (!confirm())
                return;
        }
        std::cout << resets.reset(mode, id) << std::endl;
    }
    else if (command == "log" && count == 2)
    {
        std::cout << history.log() << std::endl;
    }
    else if (command == "show" && count == 3)
    {
        std::cout << history.show(words[2]) << std::endl;
    }
    else if (command == "search" && count == 4 && words[2] == "--prefix")
    {
        std::cout << history.searchPrefix(words[3]) << std::endl;
    }
    else if (command == "search" && count == 3)
    {
        std::cout << history.search(words[2]) << std::endl;
    }
    else if (command == "branch" && count == 2)
    {
        std::cout << branches.list() << std::endl;
    }
    else if (command == "branch" && count == 3)
    {
        branches.create(words[2]);
    }
    else if (command == "checkout" && count == 3)
    {
        std::string result = branches.checkout(words[2]);
        std::cout << result << std::endl;
    }
    else if (command == "merge" && count == 3 && words[2] == "--abort")
    {
        merges.abort();
        std::cout << "Merge aborted" << std::endl;
    }
    else if (command == "merge" && count == 3)
    {
        std::cout << merges.merge(words[2]) << std::endl;
    }
    else if (command == "conflict" && count == 6 && words[2] == "resolve" && words[4] == "--use")
    {
        std::string result = merges.resolve(words[3], words[5]);
        std::cout << result << std::endl;
    }
    else if (command == "revert" && count == 3)
    {
        std::string result = commits.revert(words[2]);
        std::cout << result << std::endl;
    }
    else if (command == "remote" && count == 3)
    {
        remotes.setRemote(words[2]);
    }
    else if (command == "clone" && count == 4)
    {
        std::string result = remotes.clone(words[2], words[3]);
        std::cout << "Cloned into " << result << std::endl;
    }
    else if (command == "push" && count == 3)
    {
        std::string result = remotes.push(words[2]);
        std::cout << result << std::endl;
    }
    else if (command == "pull" && count == 3)
    {
        std::string result = remotes.pull(words[2]);
        std::cout << result << std::endl;
    }
    else if (command == "pull-request")
    {
        executePullRequest(words, count);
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
    std::cout << "git search --prefix <prefix>" << std::endl;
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
    std::cout << "git reset [--soft | --mixed | --hard] <commit_id>" << std::endl;
    std::cout << "git reset --undo (or git undo)" << std::endl;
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
            std::string words[maxWords];
            int count = split(line, words);
            if (count == 0)
                continue;
            if (count == 1 && words[0] == "exit")
                break;
            execute(words, count);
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

void ConsoleView::executePullRequest(const std::string words[], int count)
{
    if (count == 3 && words[2] == "--list")
    {
        std::cout << remotes.listRequests() << std::endl;
    }
    else if (count == 4 && words[2] == "--accept")
    {
        remotes.acceptRequest(words[3]);
        std::cout << "Pull request merged" << std::endl;
    }
    else if (count == 4 && words[2] == "--reject")
    {
        remotes.rejectRequest(words[3]);
        std::cout << "Pull request rejected" << std::endl;
    }
    else if (count == 6 && words[4] == "-m")
    {
        int id = remotes.createRequest(words[2], words[3], words[5]);
        std::cout << "Created pull request #" << id << std::endl;
    }
    else
    {
        throw VcsException("Wrong syntax. Type help");
    }
}

bool ConsoleView::confirm() const
{
    std::cout << "Uncommitted changes will be lost. Continue? (y/n) " << std::flush;
    std::string answer;
    if (std::getline(std::cin, answer) && !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y'))
        return true;
    std::cout << "Cancelled" << std::endl;
    return false;
}
