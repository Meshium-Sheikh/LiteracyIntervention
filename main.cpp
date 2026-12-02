#include <iostream>
#include <fstream>
#include <string>
using namespace std;


struct student {
	string name;
	int age;
	char grade;
};

// will store score, could be chaged to float later
struct skillArea {
	int phonics;
	int vocabulary;
	int comprehension;
	int sentenceStructure;
};

/* Ever Question has four part
* 1. Question Text
* 2. Four options
* 3. Correct Answer
* 4. The skill it belongs to
*/

struct Question {
	string text;
	string options[4];
	int correctAnswer;
	string skill;
};

Question question[12];

/* not part of the main code
//question[0].text = "Which word rhymes with bat?";
question[0].options[0] = "dog";
question[0].options[1] = "cat";
question[0].options[2] = "run";
question[0].options[3] = "fly";
question[0].correctAnswer = 1;
question[0].skill = "phonics";
*/

int main()
{	
	// Questions (1-4)
	question[0].text = "Which word rhymes with 'bat'?";
	question[0].options[0] = "cat";
	question[0].options[1] = "dog";
	question[0].options[2] = "run";
	question[0].options[3] = "fly";
	question[0].correctAnswer = 0;
	question[0].skill = "phonics";

	question[1].text = "What does the word 'brief' mean?";
	question[1].options[0] = "Very long";
	question[1].options[1] = "Short in time";
	question[1].options[2] = "Loud noise";
	question[1].options[3] = "Colorful";
	question[1].correctAnswer = 1;
	question[1].skill = "vocabulary";
	
	question[2].text = "Read: 'Tom woke up early, ate a quick breakfast, and ran to the bus stop. He made it just in time.' Why did Tom wake up early?";
	question[2].options[0] = "To eat a big lunch";
	question[2].options[1] = "To go to the park";
	question[2].options[2] = "To catch the bus";
	question[2].options[3] = "To sleep more";
	question[2].correctAnswer = 1; 
	question[2].skill = "comprehension";

	question[3].text = "Fill in the blank : The cat is hiding ______ the table.";
	question[3].options[0] = "on";
	question[3].options[1] = "under";
	question[3].options[2] = "through";
	question[3].options[3] = "loudly";
	question[3].correctAnswer = 1;
	question[3].skill = "sentence structure";

	string name;
	int ans;

	skillArea s;
	s.phonics = 0;
	s.vocabulary = 0;
	s.comprehension = 0;
	s.sentenceStructure = 0;
	

	
	// Main code to quiz and store data

	// creating file to store data
	fstream file("Student.txt", ios::app);
	
	cout << "Enter Student's Name: "; getline(cin,name);
	file << "Name: " << name << endl;
	//cout << "\n" << name << " ";

	// outputting questions and saving the answers to the file (not calculating the scores yet)
	// calculate the scores after reading the answers from the file

	for (int i = 0; i < 4; i++)
	{
		cout << "Q" << (i + 1) << "." << question[i].text << endl;
		for (int j = 0; j < 4; j++)
		{	
			cout << (j + 1) << "." << question[i].options[j] << endl;
		}
		cout << "Answer: ";
		cin >> ans;
		ans = ans - 1;
		file << "Answer " << i << " = " << ans << endl;
	}

	//*/

	

	string line;


	// closing the file
	file.close();
	
	// opening the file again to read it
	ifstream readFile("Student.txt");
	
	if (readFile.is_open())
	{
		while (getline(readFile,line))
		{
			cout << line << endl;
		}
	}
	else
	{
		cout << "Error: Unable to open file for reading." << endl;
	}
	
	return 0;
}
// where we at:
/* successfully loaded the score into file,
* the outputting and inputting is working fine
* what we have to do now is read the file, 
* calculate the scores
* and store them. 
* and that would be then end of phase 1
*/
// adding new code
