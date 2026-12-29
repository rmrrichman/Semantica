#include <semantica.h>
#include <iostream>

int main() {
	// Load init lex
	std::vector<wordEntry> baseLexicon = loadLexiconCSV("lexicon.csv", 0, 1, 2, true);

	// Load buckets
	typologyRules rules = loadTypology(
		"buckets.csv",
		"",
		"",
		"",
		""
	);

	std::cout << "Loaded words: " << baseLexicon.size() << "\n";
	std::cout << "Loaded buckets: " << rules.bucketProfiles.size() << "\n";	

	// Configure evolution settings
	evolConfig config;
	config.driftRate = 0.35;
	config.retentionRate = 0.50;
	config.randomSeed = 2504;

	// Run semantica
	evolResult result = evolveLexicon(baseLexicon, rules, config);

	// Export lexicon
	exportLexiconCSV("solarian_evolved_lexicon.csv", result.evolvedLexicon);
	exportLogTXT("solarian_drift_log.txt", result.logEntries);

	std::cout << result.logEntries.size() << " semantic shifts.\n";
	return 0;
}