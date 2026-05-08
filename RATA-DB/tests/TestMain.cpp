#include <iostream>

namespace rata::tests {
int runDocumentTests();
int runSerializationTests();
int runDiskManagerTests();
int runPageTests();
int runStorageEngineTests();
int runDatabaseApiTests();
int runQueryTests();
int runSchemaTests();
int runVersioningTests();
int runMetadataTests();
int runExplainTests();
int runStressTests();
int runPersistenceValidationTests();
int runIndexExecutionTests();
}

int main() {
    std::cout << "RATA DB tests initialized." << std::endl;
    int documentStatus = rata::tests::runDocumentTests();
    int serializationStatus = rata::tests::runSerializationTests();
    int diskStatus = rata::tests::runDiskManagerTests();
    int pageStatus = rata::tests::runPageTests();
    int storageStatus = rata::tests::runStorageEngineTests();
    int apiStatus = rata::tests::runDatabaseApiTests();
    int queryStatus = rata::tests::runQueryTests();
    int schemaStatus = rata::tests::runSchemaTests();
    int versioningStatus = rata::tests::runVersioningTests();
    int metadataStatus = rata::tests::runMetadataTests();
    int explainStatus = rata::tests::runExplainTests();
    int indexExecutionStatus = rata::tests::runIndexExecutionTests();
    int stressStatus = rata::tests::runStressTests();
    int persistenceStatus = rata::tests::runPersistenceValidationTests();

    return (documentStatus == 0 && serializationStatus == 0 && diskStatus == 0 && pageStatus == 0
            && storageStatus == 0 && apiStatus == 0 && queryStatus == 0 && schemaStatus == 0
            && versioningStatus == 0 && metadataStatus == 0 && explainStatus == 0
            && indexExecutionStatus == 0 && stressStatus == 0 && persistenceStatus == 0)
               ? 0
               : 1;
}
