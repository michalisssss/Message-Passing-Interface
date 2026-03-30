#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <math.h>

int main(int argc, char **argv){
	
	//variable declaration
	int i, j; //loop counters
	int option; //menu option
	int n; //X's element count
	int p; //processor count
	int rank; //rank of process
	int frag; //the fragment of the array each processor handles
	MPI_Status status; //receivance status
	double X[100]; //arrary X (for central processor)
	double localX[100]; //local array X (for other processors)
	double mean; //mean of array X
	double localsum; //sum of array localX
	double sum; //sum of array X;
	double localmax; //maximum value of array localX
	double max; //maximum value of array X
	double var; // varience of array X
	double localvar; //varience of array localX
	double sumvar; // component of calculationg the varience of array X
	double D[100]; //array D (for central processor)
	double localD[100]; //array localD (for other processors)
	
	//MPI initialization
	MPI_Init(&argc, &argv);
  			
	//MPI_COMM_WORLD <= common communicator for the processors
   	MPI_Comm_rank(MPI_COMM_WORLD, &rank);//rank <= processor rank
   	MPI_Comm_size(MPI_COMM_WORLD, &p);//p <= number of processes that communicate in MPI_COMM_WORLD 
  		
	do{
		if(rank == 0) //central processor
		{
			//option menu
			printf("MENU:\n");
			printf("1. Continue\n2. Exit\n");
			scanf("%d", &option);
			
			//sending selected option to the to the other processors
			for(i = 1; i < p; i++)
			{
				MPI_Send(&option, 1, MPI_INT, i, 1, MPI_COMM_WORLD);
			}	
			
			// if option 1 (Continue) isn't selected, then central processor exits (option 2) 
			if (option != 1) 
			{
				//MPI termination
				printf("Process %d exiting...\n", rank);
				MPI_Finalize();
				
				//central processor exitting
				return 0;
			}
													
			//user input
			printf("Enter the number of elements you wish the array to have:\n");
			scanf("%d", &n);
		
			//value insertion for array X
			for(i = 0; i < n; i++)
			{
				printf("Enter value for the element X[%d]:\n", i);
				scanf("%lf", &X[i]);		
			}		
		}
		else // other processors
		{
			// the other processors receiving the selected option from the central processor
			MPI_Recv(&option, 1, MPI_INT, 0, 1, MPI_COMM_WORLD, &status);
			// if option 1 (Continue) isn't selected, then central processor exits (option 2)
			if (option != 1) 
			{
				//MPI termination
				printf("Process %d exiting...\n", rank);
				MPI_Finalize();
				
				//other processors exitting
				return 0;
			}
		}
		
		frag = n/p; //the fragment of the array each processor handles

		if(rank == 0) //central processor
		{
			//central processor distributing data to the other processors
			for (i = 1; i < p; i++) //i starts from 1 because the data is being sent from processor with rank = 0 to the processors with rank = [1 to p-1]
			{
				//sending the fragment of elements of the array to the processors
           		MPI_Send(&frag, 1, MPI_INT, i, 10, MPI_COMM_WORLD); 
       		}
       		
       		for(i = 1; i < p; i++)
       		{
       			//sending the elements of array X
       			MPI_Send(&X[i * frag], frag, MPI_DOUBLE, i, 20, MPI_COMM_WORLD); //&X[i*frag] is the address of the first element of the fragmented array
			}
		
			for (i = 0; i < frag; i++)
			{
				localX[i] = X[i]; // storing in array localX of processor 0 elements [0 - frag-1] of array X
			}
		}
    	else //other processors
    	{
    		//the other processors receiving central processor's data
			MPI_Recv(&frag, 1, MPI_INT, 0, 10, MPI_COMM_WORLD, &status);//receiving the number of elements
			MPI_Recv(&localX[0], frag, MPI_DOUBLE, 0, 20, MPI_COMM_WORLD, &status);// receiving the frag = n/p elements		
		}
    	
		//a) all processes calculating sum of localX so as to calculate sum of arrary X
		localsum = 0;
		for(i = 0; i < frag; i++)
		{
			localsum = localsum + localX[i];
		}
		
		if(rank == 0) //central processor
		{
			//process 0 calculates sum of the array X
			sum = localsum; // storing central processor's localsum to sum
			for(i = 1; i < p; i++)
			{
				//central processor receiving other processors' localsum and adding it to sum (total sum)
            	MPI_Recv(&localsum, 1, MPI_DOUBLE, i, 30, MPI_COMM_WORLD, &status);
				sum = sum + localsum;
			}
		
			//calculating mean
			mean = sum/n;	
		}	
		else // other processors
		{
			//sending other processors' localsum to the central processor
       		MPI_Send(&localsum, 1, MPI_DOUBLE, 0, 30, MPI_COMM_WORLD); //sending localsum so as to calculate mean
		}
				
		//b) all processes calculating max value of array localX (localmax) so as to find the maximum value of array X
		localmax = localX[0];
		for(i = 1; i < frag; i++)
		{
			if(localX[i] > localmax)
			{
				localmax = localX[i];
			}	
		}

		if(rank == 0) //central processor
		{
			max = localmax; //setting processor's 0 localmax value as max
			for (i = 1; i < p; i++)
			{
            	MPI_Recv(&localmax, 1, MPI_DOUBLE, i, 40, MPI_COMM_WORLD, &status); // receiving other processors' localmax values
            	// finding max value
            	if(max < localmax)
				{
					max = localmax;
				} 
			}
		}	
		else // other processors
		{
			MPI_Send(&localmax, 1, MPI_DOUBLE, 0, 40, MPI_COMM_WORLD); //sending other processors' localmax values
		}	
		
		if(rank == 0) //central processor
		{
			for (i = 1; i < p; i++)
			{
				//central processor sending mean and max to the other processors
           		MPI_Send(&mean, 1, MPI_DOUBLE, i, 50, MPI_COMM_WORLD); 
           		MPI_Send(&max, 1, MPI_DOUBLE, i, 69, MPI_COMM_WORLD); 
       		}
		}
		else // other processors
		{
			//other processors receiving mean and max from central processor
			MPI_Recv(&mean, 1, MPI_DOUBLE, 0, 50, MPI_COMM_WORLD, &status); //receiving mean from the central processor
			MPI_Recv(&max, 1, MPI_DOUBLE, 0, 69, MPI_COMM_WORLD, &status); //receiving mean from the central processor
		}
		
		//c) all processes calculating the varience of array localX (localvar) so as to calculate the varience of array X (var)
		localvar = 0;
		for(i = 0; i < frag; i++)
		{
			localvar = localvar + (localX[i] - mean) * (localX[i] - mean);
		}
		
		if(rank == 0) //central processor
		{
			// storing central processor's localvar to var
			var = localvar;
			for(i = 1; i < p; i++)
			{
				// central processor receiving localvar from other processors so as to calculate var
			    MPI_Recv(&localvar, 1, MPI_DOUBLE, i, 70, MPI_COMM_WORLD, &status);
			    var = var + localvar;
			}
			var = var/n;
		}
		else // other processors
		{
			//sending other processors' localvar to the central processor
			MPI_Send(&localvar, 1, MPI_DOUBLE, 0, 70, MPI_COMM_WORLD);
		}
		
		//d) all processes calculating array localD so as to calculate array D
		for(i = 0; i < frag; i++)
		{
			localD[i] = fabs((localX[i] - max)) * fabs((localX[i] - max));
		}
			
		if(rank == 0) //central processor
		{				
			//central processor stores its localD values in D	
			for(i = 0; i < frag; i++)
			{
				D[i] = localD[i];
			}
			for(i = 1; i < p; i++)
			{
				// receiving localD values of other processors
				MPI_Recv(&localD[0], frag, MPI_DOUBLE, i, 80, MPI_COMM_WORLD, &status);
				
				// storing other processors' localD values into D
				for(j = 0; j < frag; j++)
				{
					D[(i * frag + j )] = localD[j];
				}
			}
		}
		else // other processors
		{	
			//other processors sending localD values to the central processor
			MPI_Send(&localD[0], frag, MPI_DOUBLE, 0, 80, MPI_COMM_WORLD); 	
		}
		
		if (rank == 0) //central processor
		{
			// central processor printing results
			printf("The population mean of array X is: mean = %lf\n", mean);
			printf("The max value of array X is: m = %lf\n", max);
			printf("The varience of X's elements is var = %lf\n", var);
			for(i = 0; i < n; i++)
			{
				printf("The value of the element D[%d] is: %lf \n", i, D[i]);
			}
		}		
	} while(option == 1); //Continue
	
	return 0;
}

